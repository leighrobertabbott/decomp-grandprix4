#include <gp4/gp4.h>

// pushal/popal wrapper (every register comes back unchanged) that moves the GDI pen to (x, y) with 0x005085e0
// and draws a line to (x, z) with 0x00508610: both take the same first argument; the second of the move is
// the second argument, the second of the line is the third.
// FUNCTION: GP4 0x00546690
void __stdcall FUN_00546690(int32_t x, int32_t y, int32_t z) {
    gp4::stdcall_<0x005085e0, void>(x, y);
    gp4::stdcall_<0x00508610, void>(x, z);
}
GP4_IMPL(0x00546690, FUN_00546690, "stdcall(i32, i32, i32) -> void; globals=fuzz:i32+layout=gdi_007ab53c")
