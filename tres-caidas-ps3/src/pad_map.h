#pragma once
#include <stdint.h>

/* Internal PS3 button mask.  L2 is a local 01.08 choice, not a verified
 * KOS/PSL1GHT constant; the SDK-to-mask mapping is tested separately on host. */
#define CONT_DPAD_LEFT  0x01
#define CONT_DPAD_DOWN  0x02
#define CONT_DPAD_RIGHT 0x04
#define CONT_DPAD_UP    0x08
#define CONT_START      0x10
#define CONT_SQUARE     0x20
#define CONT_CROSS      0x40
#define CONT_CIRCLE     0x80
#define CONT_TRIANGLE   0x100
#define CONT_L1         0x200
#define CONT_R1         0x400
#define CONT_SELECT     0x800
#define CONT_L2         0x1000

/* padData is a C bitfield struct in PSL1GHT.  Keeping the field reads in a
 * template lets the host test use the same mapping with a small fake struct. */
template <typename Pad>
static inline uint32_t pad_button_mask(const Pad &p) {
    uint32_t btn = 0;
    if (p.BTN_LEFT) btn |= CONT_DPAD_LEFT;
    if (p.BTN_DOWN) btn |= CONT_DPAD_DOWN;
    if (p.BTN_RIGHT) btn |= CONT_DPAD_RIGHT;
    if (p.BTN_UP) btn |= CONT_DPAD_UP;
    if (p.BTN_START) btn |= CONT_START;
    if (p.BTN_SQUARE) btn |= CONT_SQUARE;
    if (p.BTN_CROSS) btn |= CONT_CROSS;
    if (p.BTN_CIRCLE) btn |= CONT_CIRCLE;
    if (p.BTN_TRIANGLE) btn |= CONT_TRIANGLE;
    if (p.BTN_L1) btn |= CONT_L1;
    if (p.BTN_R1) btn |= CONT_R1;
    if (p.BTN_SELECT) btn |= CONT_SELECT;
    if (p.BTN_L2) btn |= CONT_L2;
    return btn;
}
