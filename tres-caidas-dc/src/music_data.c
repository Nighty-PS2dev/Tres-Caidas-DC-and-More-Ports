/* ------------------------------------------------------------------
 * music_data.c — musica del repo del juego (assets/music.mp3, del
 * repo Tres-Caidas-Dreamcast-Port) convertida a ADPCM IMA mono
 * 22050 Hz (assets/music.adpcm, bloques de 512 samples: header
 * int16 predictor + uint8 indice + 256 bytes de nibbles).
 * 3036591 samples (~137.7 s) en loop. Se incrusta con .incbin.
 * ------------------------------------------------------------------ */
extern const unsigned char music_adpcm[];
extern const unsigned char music_adpcm_end[];

__asm__(".section .rodata\n"
        ".balign 4\n"
        ".globl _music_adpcm\n"
        ".globl _music_adpcm_end\n"
        "_music_adpcm:\n"
        ".incbin \"assets/music.adpcm\"\n"
        "_music_adpcm_end:\n"
        ".section .text\n");
