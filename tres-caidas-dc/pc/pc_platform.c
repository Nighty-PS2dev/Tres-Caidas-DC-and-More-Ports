/*
 * Plataforma PC (Windows): ventana, presentacion 640x480,
 * teclado+XInput -> cont_state_t estilo KOS, audio snd_stream
 * sobre WinMM (22050 Hz mono 8-bit), timer en ms.
 */
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <mmsystem.h>
/* XInput cargado en runtime (sin lib de import): structs minimos. */
typedef struct { WORD wButtons; BYTE bLeftTrigger, bRightTrigger;
    SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY; } XINPUT_GAMEPAD_TC;
typedef struct { DWORD dwPacketNumber; XINPUT_GAMEPAD_TC Gamepad; } XINPUT_STATE_TC;
typedef DWORD (WINAPI *PFN_XInputGetState)(DWORD, XINPUT_STATE_TC*);
#define XINPUT_GAMEPAD_DPAD_UP      0x0001
#define XINPUT_GAMEPAD_DPAD_DOWN    0x0002
#define XINPUT_GAMEPAD_DPAD_LEFT    0x0004
#define XINPUT_GAMEPAD_DPAD_RIGHT   0x0008
#define XINPUT_GAMEPAD_START        0x0010
#define XINPUT_GAMEPAD_A            0x1000
#define XINPUT_GAMEPAD_B            0x2000
#define XINPUT_GAMEPAD_X            0x4000
#define XINPUT_GAMEPAD_Y            0x8000
static PFN_XInputGetState pfnXInputGetState = NULL;
static void tc_load_xinput(void) {
    const char *names[] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll", NULL };
    for (int i = 0; names[i]; i++) {
        HMODULE m = LoadLibraryA(names[i]);
        if (m) { pfnXInputGetState = (PFN_XInputGetState)GetProcAddress(m, "XInputGetState"); if (pfnXInputGetState) break; }
    }
}
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "dc/maple/controller.h"
#include "dc/maple.h"
#include "dc/sound/stream.h"
#include "dc/video.h"
#include "arch/timer.h"
#include "pc_internal.h"

static HWND hwnd = NULL;
static HDC hdc = NULL;
static HBITMAP hbm = NULL;
static BITMAPINFO bmi;
static uint32_t *dib = NULL;
static cont_state_t pad_state;
static struct { int down; int code; uint8_t *l; uint8_t *r; } tc_dummy;
static volatile int quit_flag = 0;
static struct { uint64_t t0; } tstat;

/* --- timer --- */
uint64_t timer_ms_gettime64(void) {
    return (uint64_t)(GetTickCount64());
}

/* --- video --- */
void vid_set_mode(int mode, int pixel_mode) {
    (void)mode; (void)pixel_mode;
}

/* --- maple (mando) --- */
struct tc_maple_device { int id; };
static struct tc_maple_device tc_dev;
static unsigned tc_keys_idx = 0;
static uint32_t tc_key_state = 0;

static uint32_t read_keyboard(void) {
    /* BUILD 94: WASD mueve (menus y gameplay); flechas = alternativo.
       Espacio=A (confirmar/salto), F o J=B (dash), G o K=X (golpe),
       H o L=Y, Enter=START. Q/E siguen siendo los gatillos L/R. */
    uint32_t b = 0;
    SHORT s;
    s = GetAsyncKeyState(VK_LEFT);  if (s & 0x8000) b |= CONT_DPAD_LEFT;
    s = GetAsyncKeyState(VK_RIGHT); if (s & 0x8000) b |= CONT_DPAD_RIGHT;
    s = GetAsyncKeyState(VK_UP);    if (s & 0x8000) b |= CONT_DPAD_UP;
    s = GetAsyncKeyState(VK_DOWN);  if (s & 0x8000) b |= CONT_DPAD_DOWN;
    s = GetAsyncKeyState('W');      if (s & 0x8000) b |= CONT_DPAD_UP;
    s = GetAsyncKeyState('A');      if (s & 0x8000) b |= CONT_DPAD_LEFT;
    s = GetAsyncKeyState('S');      if (s & 0x8000) b |= CONT_DPAD_DOWN;
    s = GetAsyncKeyState('D');      if (s & 0x8000) b |= CONT_DPAD_RIGHT;
    /* BUILD 95: J=golpear (X), K=saltar (A), L=dash (B).
       Alternativos: Espacio=A, F=B, G=X, H=Y. */
    s = GetAsyncKeyState('J');      if (s & 0x8000) b |= CONT_X;
    s = GetAsyncKeyState('K');      if (s & 0x8000) b |= CONT_A;
    s = GetAsyncKeyState('L');      if (s & 0x8000) b |= CONT_B;
    s = GetAsyncKeyState(VK_SPACE); if (s & 0x8000) b |= CONT_A;
    s = GetAsyncKeyState('F');      if (s & 0x8000) b |= CONT_B;
    s = GetAsyncKeyState('G');      if (s & 0x8000) b |= CONT_X;
    s = GetAsyncKeyState('I');      if (s & 0x8000) b |= CONT_Y;
    /* BUILD 96: Enter confirma (A); P = START (pausa / jugar) */
    s = GetAsyncKeyState(VK_RETURN); if (s & 0x8000) b |= CONT_A;
    s = GetAsyncKeyState('P');      if (s & 0x8000) b |= CONT_START;
    return b;
}

static void poll_pad(void) {
    memset(&pad_state, 0, sizeof(pad_state));
    pad_state.buttons = read_keyboard();
    uint8_t lt = 0, rt = 0;
    SHORT s;
    s = GetAsyncKeyState('Q'); if (s & 0x8000) lt = 255;
    s = GetAsyncKeyState('E'); if (s & 0x8000) rt = 255;
    pad_state.l = lt;
    pad_state.r = rt;
    pad_state.ltrig = lt;
    pad_state.rtrig = rt;
    XINPUT_STATE_TC xs;
    memset(&xs, 0, sizeof(xs));
    if (!pfnXInputGetState) tc_load_xinput();
    if (pfnXInputGetState && pfnXInputGetState(0, &xs) == ERROR_SUCCESS) {
        WORD w = xs.Gamepad.wButtons;
        if (w & XINPUT_GAMEPAD_DPAD_UP) pad_state.buttons |= CONT_DPAD_UP;
        if (w & XINPUT_GAMEPAD_DPAD_DOWN) pad_state.buttons |= CONT_DPAD_DOWN;
        if (w & XINPUT_GAMEPAD_DPAD_LEFT) pad_state.buttons |= CONT_DPAD_LEFT;
        if (w & XINPUT_GAMEPAD_DPAD_RIGHT) pad_state.buttons |= CONT_DPAD_RIGHT;
        if (w & XINPUT_GAMEPAD_A) pad_state.buttons |= CONT_A;
        if (w & XINPUT_GAMEPAD_B) pad_state.buttons |= CONT_B;
        if (w & XINPUT_GAMEPAD_X) pad_state.buttons |= CONT_X;
        if (w & XINPUT_GAMEPAD_Y) pad_state.buttons |= CONT_Y;
        if (w & XINPUT_GAMEPAD_START) pad_state.buttons |= CONT_START;
        SHORT lx = xs.Gamepad.sThumbLX, ly = xs.Gamepad.sThumbLY;
        const SHORT DZ = 8000;
        if (lx > DZ) pad_state.joyx = (int8_t)((lx - DZ) * 127 / (32767 - DZ));
        else if (lx < -DZ) pad_state.joyx = (int8_t)((lx + DZ) * 127 / (32767 - DZ));
        if (ly > DZ) pad_state.joyy = (int8_t)((ly - DZ) * 127 / (32767 - DZ));
        else if (ly < -DZ) pad_state.joyy = (int8_t)((ly + DZ) * 127 / (32767 - DZ));
        if (xs.Gamepad.bLeftTrigger > 30) {
            pad_state.l = xs.Gamepad.bLeftTrigger;
            pad_state.ltrig = xs.Gamepad.bLeftTrigger;
        }
        if (xs.Gamepad.bRightTrigger > 30) {
            pad_state.r = xs.Gamepad.bRightTrigger;
            pad_state.rtrig = xs.Gamepad.bRightTrigger;
        }
    }
    tc_mouse_augment(&pad_state);   /* BUILD 94: mouse en los menus */
    (void)tc_keys_idx; (void)tc_key_state;
}

maple_device_t *maple_enum_type(int index, int func) {
    (void)func;
    return (index == 0) ? (maple_device_t *)&tc_dev : NULL;
}
void *maple_dev_status(maple_device_t *dev) {
    (void)dev;
    poll_pad();
    return &pad_state;
}

/* --- snd_stream sobre WinMM --- */
typedef struct tc_snd {
    snd_stream_cb_t cb;
    int sample_size;
    unsigned hz;
    HWAVEOUT hwo;
    WAVEHDR wh[4];
    unsigned char *bufs[4];
    int cur;
    int started;
} tc_snd_t;

static tc_snd_t tc_snd_inst;

static void CALLBACK tc_wave_cb(HWAVEOUT hwo, UINT msg, DWORD_PTR inst, DWORD_PTR p1, DWORD_PTR p2) {
    (void)hwo; (void)p1; (void)p2;
    tc_snd_t *s = (tc_snd_t *)inst;
    if (msg == WOM_DONE && s->started) {
        WAVEHDR *wh = (WAVEHDR *)(uintptr_t)p1;
        int got = 0;
        void *r = s->cb(s, 2048, &got);
        if (r && got > 0) {
            if (got > 2048) got = 2048;
            memcpy(wh->lpData, r, got * s->sample_size);
            if (got < 2048) memset(wh->lpData + got * s->sample_size, 0, (2048 - got) * s->sample_size);
            wh->dwBufferLength = 2048 * s->sample_size;
        } else {
            memset(wh->lpData, 0, wh->dwBufferLength);
        }
        waveOutWrite(s->hwo, wh, sizeof(WAVEHDR));
    }
}

void snd_stream_init(void) {
    memset(&tc_snd_inst, 0, sizeof(tc_snd_inst));
}

snd_stream_hnd_t snd_stream_alloc(snd_stream_cb_t cb, int sample_size) {
    tc_snd_inst.cb = cb;
    tc_snd_inst.sample_size = sample_size;
    return &tc_snd_inst;
}

int snd_stream_start(snd_stream_hnd_t hnd, int samples_sec, int toggle) {
    (void)toggle;
    tc_snd_t *s = (tc_snd_t *)hnd;
    s->hz = (unsigned)samples_sec;
    WAVEFORMATEX wfx;
    memset(&wfx, 0, sizeof(wfx));
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = 1;
    wfx.nSamplesPerSec = (DWORD)samples_sec;
    wfx.wBitsPerSample = (WORD)(s->sample_size * 8);
    wfx.nBlockAlign = (WORD)(s->sample_size * 1);
    wfx.nAvgBytesPerSec = (DWORD)samples_sec * s->sample_size;
    MMRESULT mm = waveOutOpen(&s->hwo, WAVE_MAPPER, &wfx, (DWORD_PTR)tc_wave_cb, (DWORD_PTR)s, CALLBACK_FUNCTION);
    if (mm != MMSYSERR_NOERROR) { s->hwo = NULL; return -1; }
    for (int i = 0; i < 4; i++) {
        s->bufs[i] = (unsigned char *)malloc(2048 * s->sample_size);
        memset(&s->wh[i], 0, sizeof(s->wh[i]));
        s->wh[i].lpData = (LPSTR)s->bufs[i];
        s->wh[i].dwBufferLength = 2048 * s->sample_size;
        waveOutPrepareHeader(s->hwo, &s->wh[i], sizeof(WAVEHDR));
    }
    s->started = 1;
    for (int i = 0; i < 4; i++) {
        int got = 0;
        void *r = s->cb(s, 2048, &got);
        if (r && got > 0) {
            if (got > 2048) got = 2048;
            memcpy(s->wh[i].lpData, r, got * s->sample_size);
            if (got < 2048) memset(s->wh[i].lpData + got * s->sample_size, 0, (2048 - got) * s->sample_size);
        }
        waveOutWrite(s->hwo, &s->wh[i], sizeof(WAVEHDR));
    }
    return 0;
}

int snd_stream_queue_go(snd_stream_hnd_t hnd) { (void)hnd; return 0; }
void snd_stream_poll(snd_stream_hnd_t hnd) { (void)hnd; }
void snd_stream_shutdown(void) {
    tc_snd_t *s = &tc_snd_inst;
    if (s->hwo) {
        s->started = 0;
        waveOutReset(s->hwo);
        waveOutClose(s->hwo);
        s->hwo = NULL;
    }
}

/* --- mouse (BUILD 94): coordenadas cliente -> espacio 640x480 --- */
static int tc_mx = -1, tc_my = -1, tc_mdown = 0, tc_mclick = 0, tc_wheel_acc = 0;
static int tc_client_w = 640, tc_client_h = 480;

void tc_mouse_get(int *x, int *y, int *down) {
    if (tc_mx < 0) { *x = -1; *y = -1; *down = 0; return; }
    *x = tc_mx * 640 / (tc_client_w > 0 ? tc_client_w : 640);
    *y = tc_my * 480 / (tc_client_h > 0 ? tc_client_h : 480);
    *down = tc_mdown;
}
int tc_mouse_take_click(void) { int c = tc_mclick; tc_mclick = 0; return c; }
int tc_mouse_wheel(void) { int w = tc_wheel_acc; tc_wheel_acc = 0; return w; }

static LRESULT CALLBACK tc_wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_DESTROY) { quit_flag = 1; PostQuitMessage(0); return 0; }
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_MOUSEMOVE) {
        tc_mx = (int)(short)LOWORD(lp);
        tc_my = (int)(short)HIWORD(lp);
        return 0;
    }
    if (msg == WM_LBUTTONDOWN) { tc_mdown = 1; tc_mclick = 1; return 0; }
    if (msg == WM_LBUTTONUP) { tc_mdown = 0; return 0; }
    if (msg == WM_MOUSEWHEEL) {
        tc_wheel_acc += (int)(short)HIWORD(wp) / 120;
        return 0;
    }
    if (msg == WM_SIZE) {
        tc_client_w = (int)LOWORD(lp);
        tc_client_h = (int)HIWORD(lp);
        return 0;
    }
    return DefWindowProc(h, msg, wp, lp);
}

void tc_platform_init(void *hinst, int show) {
    (void)show;
    HINSTANCE hi = (HINSTANCE)hinst;
    WNDCLASS wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = tc_wndproc;
    wc.hInstance = hi;
    wc.lpszClassName = "TresCaidasPC";
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClass(&wc);
    hwnd = CreateWindowEx(0, "TresCaidasPC", "Tres Caidas PC BUILD 96",
        WS_OVERLAPPED | WS_SYSMENU | WS_CAPTION | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 656, 519,
        NULL, NULL, hi, NULL);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    hdc = GetDC(hwnd);
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = 640;
    bmi.bmiHeader.biHeight = -480;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biHeight = -480;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    hbm = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, (void **)&dib, NULL, 0);
    { RECT rc; if (hwnd && GetClientRect(hwnd, &rc)) {
        tc_client_w = (int)(rc.right - rc.left);
        tc_client_h = (int)(rc.bottom - rc.top);
    } }
    tc_raster_set_fb(dib);   /* el rasterizador dibuja directo en el DIB: present sin copia */
    (void)tstat.t0;
}

void tc_platform_present(const uint32_t *fb) {
    if (!dib) return;
    if (fb != dib) memcpy(dib, fb, 640 * 480 * sizeof(uint32_t));
    SetDIBitsToDevice(hdc, 0, 0, 640, 480, 0, 0, 0, 480, dib, &bmi, DIB_RGB_COLORS);
    MSG msg;
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        if (msg.message == WM_QUIT) quit_flag = 1;
    }
    if (quit_flag) ExitProcess(0);
}
