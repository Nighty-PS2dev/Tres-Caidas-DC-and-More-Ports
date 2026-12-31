import os, re

out = open('para_revisar.txt', 'w', encoding='utf-8')

def leer(p):
    return open(p, encoding='utf-8', errors='replace').read().splitlines()

def buscar(p, patron, margen=6):
    if not os.path.exists(p):
        out.write(f'\n=== NO EXISTE {p}\n')
        return
    L = leer(p)
    ver = set()
    for i, l in enumerate(L):
        if re.search(patron, l):
            ver.update(range(max(0, i - margen), min(len(L), i + margen + 1)))
    out.write(f'\n=== {p}\n')
    for i in sorted(ver):
        out.write(f'{i+1}: {L[i][:200]}\n')

b = 'tres-caidas-dc/'
entrada = r'joy|XInput|CONT_|cont_state|maple|GetAsyncKeyState|VK_'
audio = r'snd_stream|waveOut|au_cb|audio_frame|audio_init|AU_'

buscar(b + 'pc/pc_platform.c', entrada + '|' + audio, 10)
buscar(b + 'pc/shim/dc/maple/controller.h', r'.')
buscar(b + 'pc/shim/dc/maple.h', r'.')
buscar(b + 'src/main.c', r'joyx|CONT_DPAD|maple_|audio_')
buscar(b + 'src/audio.c', audio, 12)

out.write('\n=== ARCHIVOS PS2\n')
for d in ('tres-caidas-ps2', b + 'ps2', b + 'src'):
    for raiz, _, fs in os.walk(d):
        for f in fs:
            p = os.path.join(raiz, f)
            out.write(f'{os.path.getsize(p):>10}  {p}\n')
out.close()
print('Listo: para_revisar.txt')