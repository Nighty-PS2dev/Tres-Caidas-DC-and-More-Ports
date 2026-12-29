extern const unsigned char font_ttf[];
extern const unsigned char font_ttf_end[];

__asm__(".section .rodata\n"
        ".balign 4\n"
        ".globl font_ttf\n"
        ".globl font_ttf_end\n"
        "font_ttf:\n"
        ".incbin \"assets/font.ttf\"\n"
        "font_ttf_end:\n"
        ".section .text\n");