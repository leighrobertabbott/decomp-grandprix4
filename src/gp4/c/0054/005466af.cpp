#include <gp4/gp4.h>

// pushal/popal wrapper (every register comes back unchanged) that moves the GDI pen to (x, y) with 0x005085e0
// and draws a line with 0x00508610 whose first argument is the third one and whose second is the move's
// second argument y.
// FUNCTION: GP4 0x005466af
void __stdcall FUN_005466af(int32_t x, int32_t y, int32_t z) {
    gp4::stdcall_<0x005085e0, void>(x, y);
    gp4::stdcall_<0x00508610, void>(z, y);
}
GP4_IMPL(0x005466af, FUN_005466af, "stdcall(i32, i32, i32) -> void; globals=fuzz:i32+layout=gdi_007ab53c")
