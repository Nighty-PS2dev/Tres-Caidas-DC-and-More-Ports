#include "pad_map.h"
#include <cassert>
#include <cstdio>

// Host stand-in for the PSL1GHT padData bitfields.  This tests the field
// reads and the internal mask, not the SDK's physical struct layout.
struct FakePad {
    unsigned BTN_LEFT:1, BTN_DOWN:1, BTN_RIGHT:1, BTN_UP:1;
    unsigned BTN_START:1, BTN_SQUARE:1, BTN_CROSS:1, BTN_CIRCLE:1;
    unsigned BTN_TRIANGLE:1, BTN_L1:1, BTN_R1:1, BTN_SELECT:1, BTN_L2:1;
};

int main() {
    FakePad p = {};
    assert(pad_button_mask(p) == 0);
#define CHECK(field, mask) do { \
    p = FakePad{}; \
    p.field = 1; \
    assert(pad_button_mask(p) == (mask)); \
} while (0)
    CHECK(BTN_LEFT, CONT_DPAD_LEFT);
    CHECK(BTN_DOWN, CONT_DPAD_DOWN);
    CHECK(BTN_RIGHT, CONT_DPAD_RIGHT);
    CHECK(BTN_UP, CONT_DPAD_UP);
    CHECK(BTN_START, CONT_START);
    CHECK(BTN_SQUARE, CONT_SQUARE);
    CHECK(BTN_CROSS, CONT_CROSS);
    CHECK(BTN_CIRCLE, CONT_CIRCLE);
    CHECK(BTN_TRIANGLE, CONT_TRIANGLE);
    CHECK(BTN_L1, CONT_L1);
    CHECK(BTN_R1, CONT_R1);
    CHECK(BTN_SELECT, CONT_SELECT);
    CHECK(BTN_L2, CONT_L2);
#undef CHECK
    p = FakePad{};
    p.BTN_L2 = 1;
    p.BTN_SELECT = 1;
    p.BTN_TRIANGLE = 1;
    assert(pad_button_mask(p) == (CONT_L2 | CONT_SELECT | CONT_TRIANGLE));
    std::puts("OK padData field mapping, L2/SELECT mask and combined buttons");
    return 0;
}
