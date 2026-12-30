extern const unsigned char music_adpcm[];
extern const unsigned char music_adpcm_end[];

__asm__(".section .rodata\n"
        ".balign 4\n"
        ".globl music_adpcm\n"
        ".globl music_adpcm_end\n"
        "music_adpcm:\n"
        ".incbin \"assets/music.adpcm\"\n"
        "music_adpcm_end:\n"
        ".section .text\n");