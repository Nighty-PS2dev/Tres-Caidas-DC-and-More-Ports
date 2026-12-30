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
#define XINPUT_GAMEPAD_BACK         0x0020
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
static volatile int quit_flag = 0;
#include <stdio.h>
#include <stdarg.h>
static void tc_diag(const char *f, ...) {
    FILE *o = fopen("diag.txt", "a"); if (!o) return;
    va_list a; va_start(a, f); vfprintf(o, f, a); va_end(a); fclose(o);
}
static struct { uint64_t t0; } tstat;

/* --- timer --- */
static LARGE_INTEGER tc_qpc_freq;
uint64_t timer_ms_gettime64(void) {
    /* BUILD 98: QPC (preciso) en vez de GetTickCount64 (cuantizado a
       ~15,6 ms, lo que hacia temblar el dt y el limite de 60 fps) */
    if (tc_qpc_freq.QuadPart == 0) QueryPerformanceFrequency(&tc_qpc_freq);
    if (tc_qpc_freq.QuadPart == 0) return (uint64_t)GetTickCount64();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (uint64_t)(t.QuadPart * 1000 / tc_qpc_freq.QuadPart);
}

/* --- video --- */
void vid_set_mode(int mode, int pixel_mode) {
    (void)mode; (void)pixel_mode;
}

/* --- maple (mando) --- */
struct tc_maple_device { int id; };
static struct tc_maple_device tc_dev;
static int tc_mdown, tc_mclick, tc_wheel_acc;   /* BUILD 100: declaradas antes de poll_pad (definicion abajo) */
static unsigned tc_keys_idx = 0;
static uint32_t tc_key_state = 0;

static uint32_t read_keyboard(void) {
    /* BUILD 94: WASD mueve (menus y gameplay); flechas = alternativo.
       Espacio=A (confirmar/salto), F o J=B (dash), G o K=X (golpe),
       H o L=Y. Enter=A (+Z: JUGAR en el lobby). Q/E siguen siendo los gatillos L/R. */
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
    s = GetAsyncKeyState(VK_RETURN); if (s & 0x8000) b |= CONT_A | CONT_Z;   /* BUILD 99: Enter tambien confirma JUGAR */
    s = GetAsyncKeyState('P');      if (s & 0x8000) b |= CONT_START;
    /* BUILD 98: ESC = salir/pausa (lo procesa main.c en PC) */
    s = GetAsyncKeyState(VK_ESCAPE); if (s & 0x8000) b |= CONT_C;
    return b;
}

static void poll_pad(void) {
    memset(&pad_state, 0, sizeof(pad_state));
    /* BUILD 100: minimizado o sin el foco -> controles apagados */
    if (!hwnd || IsIconic(hwnd) || GetForegroundWindow() != hwnd) {
        tc_mdown = 0; tc_mclick = 0; tc_wheel_acc = 0;
        return;
    }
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
        if (w & XINPUT_GAMEPAD_BACK) pad_state.buttons |= CONT_C;
        SHORT lx = xs.Gamepad.sThumbLX, ly = xs.Gamepad.sThumbLY;
        const SHORT DZ = 11000;   /* BUILD 100: zona muerta mas grande (sticks con deriva) */
        int jx = 0, jy = 0;
        if (lx > DZ) jx = (lx - DZ) * 127 / (32767 - DZ);
        else if (lx < -DZ) jx = (lx + DZ) * 127 / (32767 - DZ);
        if (ly > DZ) jy = (ly - DZ) * 127 / (32767 - DZ);
        else if (ly < -DZ) jy = (ly + DZ) * 127 / (32767 - DZ);
        /* BUILD 100: clamp antes del cast (el cast int8 desbordaba) */
        if (jx > 127) jx = 127; else if (jx < -127) jx = -127;
        if (jy > 127) jy = 127; else if (jy < -127) jy = -127;
        pad_state.joyx = (int8_t)jx;
        pad_state.joyy = (int8_t)jy;
        if (xs.Gamepad.bLeftTrigger > 30) {
            pad_state.l = xs.Gamepad.bLeftTrigger;
            pad_state.ltrig = xs.Gamepad.bLeftTrigger;
        }
        if (xs.Gamepad.bRightTrigger > 30) {
            pad_state.r = xs.Gamepad.bRightTrigger;
            pad_state.rtrig = xs.Gamepad.bRightTrigger;
        }
    }
    unsigned antes = (unsigned)pad_state.buttons;
    tc_mouse_augment(&pad_state);
    { static int n; if (n++ % 30 == 0) {
        tc_diag("pad antes=%x despues=%x joy=%d,%d xinput lx=%d ly=%d b=%x teclas:",
            antes, (unsigned)pad_state.buttons, (int)pad_state.joyx, (int)pad_state.joyy,
            xs.Gamepad.sThumbLX, xs.Gamepad.sThumbLY, xs.Gamepad.wButtons);
        for (int k = 1; k < 256; k++) if (GetAsyncKeyState(k) & 0x8000) tc_diag(" %d", k);
        tc_diag("\n"); } }   /* BUILD 94: mouse en los menus */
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

/* --- snd_stream sobre WinMM ---
   Igual que en KOS: el 2o parametro de snd_stream_alloc y los pedidos del
   callback son BYTES (PCM 16 bits mono). Los buffers se rellenan desde
   snd_stream_poll(), en el hilo del juego: la FIFO de audio.c no tiene
   locks y WinMM no permite llamar waveOutWrite desde su callback. */
#define TC_SND_NBUF 4
typedef struct tc_snd {
    snd_stream_cb_t cb;
    int bytes;                    /* por buffer */
    HWAVEOUT hwo;
    WAVEHDR wh[TC_SND_NBUF];
    unsigned char *bufs[TC_SND_NBUF];
    int next;
} tc_snd_t;

static tc_snd_t tc_snd_inst;

static void tc_snd_fill(tc_snd_t *s, int i) {
    int got = 0;
    void *r = s->cb(s, s->bytes, &got);
    if (!r || got < 0) got = 0;
    if (got > s->bytes) got = s->bytes;
    if (got) memcpy(s->bufs[i], r, (size_t)got);
    memset(s->bufs[i] + got, 0, (size_t)(s->bytes - got));
    MMRESULT r2 = waveOutWrite(s->hwo, &s->wh[i], sizeof(WAVEHDR));
    { static int n; if (n++ % 40 == 0) {
        int pico = 0; const short *m = (const short *)s->bufs[i];
        for (int k = 0; k < s->bytes / 2; k++) { int v = abs(m[k]); if (v > pico) pico = v; }
        tc_diag("audio bloque=%d got=%d pico=%d write=%u\n", n, got, pico, (unsigned)r2); } }
}

int snd_stream_init(void) {
    memset(&tc_snd_inst, 0, sizeof(tc_snd_inst));
    return 0;
}

snd_stream_hnd_t snd_stream_alloc(snd_stream_cb_t cb, int bufsize) {
    tc_snd_inst.cb = cb;
    tc_snd_inst.bytes = (bufsize > 0 ? bufsize : 4096) / 2;
    return &tc_snd_inst;
}

int snd_stream_start(snd_stream_hnd_t hnd, int freq, int stereo) {
    tc_snd_t *s = (tc_snd_t *)hnd;
    WAVEFORMATEX wfx;
    memset(&wfx, 0, sizeof(wfx));
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = stereo ? 2 : 1;
    wfx.nSamplesPerSec = (DWORD)freq;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = (WORD)(wfx.nChannels * 2);
    wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;
    tc_diag("audio abriendo freq=%d bytes=%d dispositivos=%u\n", freq, s->bytes, waveOutGetNumDevs());
    if (waveOutOpen(&s->hwo, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
        s->hwo = NULL;
        return -1;
    }
    for (int i = 0; i < TC_SND_NBUF; i++) {
        s->bufs[i] = (unsigned char *)malloc((size_t)s->bytes);
        if (!s->bufs[i]) return -1;
        memset(&s->wh[i], 0, sizeof(s->wh[i]));
        s->wh[i].lpData = (LPSTR)s->bufs[i];
        s->wh[i].dwBufferLength = (DWORD)s->bytes;
        waveOutPrepareHeader(s->hwo, &s->wh[i], sizeof(WAVEHDR));
        tc_snd_fill(s, i);
    }
    s->next = 0;
    return 0;
}

int snd_stream_queue_go(snd_stream_hnd_t hnd) { (void)hnd; return 0; }
void snd_stream_poll(snd_stream_hnd_t hnd) {
    tc_snd_t *s = (tc_snd_t *)hnd;
    if (!s || !s->hwo) return;
    for (int i = 0; i < TC_SND_NBUF && (s->wh[s->next].dwFlags & WHDR_DONE); i++) {
        tc_snd_fill(s, s->next);
        s->next = (s->next + 1) % TC_SND_NBUF;
    }
}
void snd_stream_shutdown(void) {
    tc_snd_t *s = &tc_snd_inst;
    if (!s->hwo) return;
    waveOutReset(s->hwo);
    for (int i = 0; i < TC_SND_NBUF; i++) {
        if (s->bufs[i]) waveOutUnprepareHeader(s->hwo, &s->wh[i], sizeof(WAVEHDR));
        free(s->bufs[i]);
        s->bufs[i] = NULL;
    }
    waveOutClose(s->hwo);
    s->hwo = NULL;
}

/* --- mouse (BUILD 94): coordenadas cliente -> espacio 640x480 --- */
static int tc_mx = -1, tc_my = -1, tc_mdown = 0, tc_mclick = 0, tc_wheel_acc = 0;
static int tc_client_w = 640, tc_client_h = 480;
static int dib_w = 640, dib_h = 480;   /* BUILD 98: tamano del framebuffer */
extern float r_ui_scale, r_ui_ox, r_ui_oy;   /* render.c */

/* rect destino del DIB dentro del cliente (letterbox, misma cuenta en
   present y en el mapeo del mouse) */
static void tc_dest_rect(int cw, int ch, int *dx, int *dy, int *dw, int *dh) {
    float sx = (float)cw / (float)dib_w, sy = (float)ch / (float)dib_h;
    float sc = sx < sy ? sx : sy;
    *dw = (int)(dib_w * sc); *dh = (int)(dib_h * sc);
    *dx = (cw - *dw) / 2; *dy = (ch - *dh) / 2;
}

void tc_mouse_get(int *x, int *y, int *down) {
    if (tc_mx < 0) { *x = -1; *y = -1; *down = 0; return; }
    int dx, dy, dw, dh;
    tc_dest_rect(tc_client_w, tc_client_h, &dx, &dy, &dw, &dh);
    /* BUILD 98: cliente -> pixeles del fb -> espacio logico 640x480 */
    float fx = (float)(tc_mx - dx) * (float)dib_w / (float)(dw > 0 ? dw : 1);
    float fy = (float)(tc_my - dy) * (float)dib_h / (float)(dh > 0 ? dh : 1);
    *x = (int)((fx - r_ui_ox) / r_ui_scale);
    *y = (int)((fy - r_ui_oy) / r_ui_scale);
    *down = tc_mdown;
}
int tc_mouse_take_click(void) { int c = tc_mclick; tc_mclick = 0; return c; }
int tc_mouse_wheel(void) { int w = tc_wheel_acc; tc_wheel_acc = 0; return w; }

static int tc_fs = 0;
static WINDOWPLACEMENT tc_fs_wp;
static void tc_toggle_fullscreen(void) {
    if (!hwnd) return;
    if (!tc_fs) {
        memset(&tc_fs_wp, 0, sizeof(tc_fs_wp));
        tc_fs_wp.length = sizeof(tc_fs_wp);
        GetWindowPlacement(hwnd, &tc_fs_wp);
        RECT mr = { 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) };
        HMONITOR hm = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi; mi.cbSize = sizeof(mi);
        if (hm && GetMonitorInfo(hm, &mi)) mr = mi.rcMonitor;
        SetWindowLongPtr(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        ShowCursor(TRUE);   /* BUILD 99: el mouse se ve en pantalla completa */
        SetWindowPos(hwnd, HWND_TOP, mr.left, mr.top,
                     mr.right - mr.left, mr.bottom - mr.top,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        tc_fs = 1;
    } else {
        ShowCursor(TRUE);
        SetWindowLongPtr(hwnd, GWL_STYLE,
            WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME |
            WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_VISIBLE);
        SetWindowPlacement(hwnd, &tc_fs_wp);
        SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0,
                     SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
        tc_fs = 0;
    }
}

static LRESULT CALLBACK tc_wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_DESTROY) { quit_flag = 1; PostQuitMessage(0); return 0; }
    if (msg == WM_KEYDOWN) {
        /* BUILD 98: F11 (o Alt+Enter) = pantalla completa, sin repetir */
        if ((wp == VK_F11 ||
             (wp == VK_RETURN && (GetAsyncKeyState(VK_MENU) & 0x8000))) &&
            !(lp & 0x40000000))
            tc_toggle_fullscreen();
        return 0;
    }
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_MOUSEMOVE) {
        tc_mx = (int)(short)LOWORD(lp);
        tc_my = (int)(short)HIWORD(lp);
        return 0;
    }
    if (msg == WM_LBUTTONDOWN) { tc_mx = (int)(short)LOWORD(lp); tc_my = (int)(short)HIWORD(lp); tc_mdown = 1; tc_mclick = 1; return 0; }   /* BUILD 99: coords en el click */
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
    hwnd = CreateWindowEx(0, "TresCaidasPC", "Tres Caidas PC BUILD 100",
        WS_OVERLAPPED | WS_SYSMENU | WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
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

/* BUILD 98: la grafica cambia fb/ventana (resolucion o 4:3 <-> 16:9) */
void tc_platform_set_video(int fbw, int fbh, int winw, int winh) {
    if (fbw != dib_w || fbh != dib_h) {
        if (hbm) { DeleteObject(hbm); hbm = NULL; }
        dib_w = fbw; dib_h = fbh;
        bmi.bmiHeader.biWidth = dib_w;
        bmi.bmiHeader.biHeight = -dib_h;
        hbm = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, (void **)&dib, NULL, 0);
        if (hbm) { tc_raster_set_fb(dib); tc_raster_set_size(dib_w, dib_h); }
    }
    if (hwnd && !tc_fs && winw > 0 && winh > 0) {
        RECT rc = { 0, 0, winw, winh };
        AdjustWindowRect(&rc, GetWindowLongPtr(hwnd, GWL_STYLE), FALSE);
        int ww = rc.right - rc.left, wh = rc.bottom - rc.top;
        int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
        if (ww > sw) ww = sw;
        if (wh > sh) wh = sh;
        SetWindowPos(hwnd, NULL, 0, 0, ww, wh, SWP_NOMOVE | SWP_NOZORDER);
    }
}

void tc_request_quit(void) {
    snd_stream_shutdown();
    ExitProcess(0);
}

static void tc_pump_messages(void) {
    MSG msg;
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        if (msg.message == WM_QUIT) quit_flag = 1;
    }
}

void tc_platform_present(const uint32_t *fb) {
    if (!dib) return;
    /* BUILD 98: limite de 60 fps con deadline; mientras espera se
       bombean mensajes (la ventana sigue respondiendo) */
    static uint64_t deadline = 0;
    uint64_t now = timer_ms_gettime64();
    if (!deadline || now > deadline + 250) deadline = now + 16;
    while (now < deadline) {
        tc_pump_messages();
        if (quit_flag) ExitProcess(0);
        Sleep(1);
        now = timer_ms_gettime64();
    }
    deadline += 16;
    if (fb != dib) memcpy(dib, fb, (size_t)dib_w * dib_h * sizeof(uint32_t));
    /* estirar el DIB a la ventana conservando aspecto (letterbox) */
    RECT rc;
    GetClientRect(hwnd, &rc);
    int cw = (int)(rc.right - rc.left), ch = (int)(rc.bottom - rc.top);
    if (cw <= 0 || ch <= 0) { cw = dib_w; ch = dib_h; }
    int dx, dy, dw, dh;
    tc_dest_rect(cw, ch, &dx, &dy, &dw, &dh);
    HBRUSH br = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RECT bar;
    bar.left = 0; bar.top = 0; bar.right = cw; bar.bottom = dy;
    FillRect(hdc, &bar, br);
    bar.top = dy + dh; bar.bottom = ch;
    FillRect(hdc, &bar, br);
    bar.left = 0; bar.top = dy; bar.right = dx; bar.bottom = dy + dh;
    FillRect(hdc, &bar, br);
    bar.left = dx + dw; bar.right = cw;
    FillRect(hdc, &bar, br);
    StretchDIBits(hdc, dx, dy, dw, dh, 0, 0, dib_w, dib_h, dib, &bmi, DIB_RGB_COLORS, SRCCOPY);
    tc_pump_messages();
    if (quit_flag) ExitProcess(0);
}
