import shutil
p = 'tres-caidas-dc/pc/pc_platform.c'
s = open(p, encoding='utf-8', newline='').read()
assert 'tc_diag' not in s, 'ya estaba aplicado'
shutil.copy(p, p + '.antes_diag')

def cambia(viejo, nuevo):
    global s
    assert s.count(viejo) == 1, 'no encontrado: ' + viejo
    s = s.replace(viejo, nuevo)

cambia('static volatile int quit_flag = 0;', r'''static volatile int quit_flag = 0;
#include <stdio.h>
#include <stdarg.h>
static void tc_diag(const char *f, ...) {
    FILE *o = fopen("diag.txt", "a"); if (!o) return;
    va_list a; va_start(a, f); vfprintf(o, f, a); va_end(a); fclose(o);
}''')

cambia('    tc_mouse_augment(&pad_state);', r'''    unsigned antes = (unsigned)pad_state.buttons;
    tc_mouse_augment(&pad_state);
    { static int n; if (n++ % 30 == 0) {
        tc_diag("pad antes=%x despues=%x joy=%d,%d xinput lx=%d ly=%d b=%x teclas:",
            antes, (unsigned)pad_state.buttons, (int)pad_state.joyx, (int)pad_state.joyy,
            xs.Gamepad.sThumbLX, xs.Gamepad.sThumbLY, xs.Gamepad.wButtons);
        for (int k = 1; k < 256; k++) if (GetAsyncKeyState(k) & 0x8000) tc_diag(" %d", k);
        tc_diag("\n"); } }''')

cambia('    waveOutWrite(s->hwo, &s->wh[i], sizeof(WAVEHDR));', r'''    MMRESULT r2 = waveOutWrite(s->hwo, &s->wh[i], sizeof(WAVEHDR));
    { static int n; if (n++ % 40 == 0) {
        int pico = 0; const short *m = (const short *)s->bufs[i];
        for (int k = 0; k < s->bytes / 2; k++) { int v = abs(m[k]); if (v > pico) pico = v; }
        tc_diag("audio bloque=%d got=%d pico=%d write=%u\n", n, got, pico, (unsigned)r2); } }''')

cambia('    if (waveOutOpen(', r'''    tc_diag("audio abriendo freq=%d bytes=%d dispositivos=%u\n", freq, s->bytes, waveOutGetNumDevs());
    if (waveOutOpen(''')

open(p, 'w', encoding='utf-8', newline='').write(s)
print('Listo')