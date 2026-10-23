#include <gp4/gp4.h>

// Posts the message 0x408 to the window handle in [0x00b1c7f0] through 0x0046ae90 (PostMessageA + pump)
// when the flag byte 0x007ad869 is clear; otherwise runs the frame-start routine 0x00510037. The
// original wraps the body in pushal/popal, so every register comes back as it went in.
// FUNCTION: GP4 0x0051d1a8
void __cdecl FUN_0051d1a8() {
    if (GP4_GLOBAL(uint8_t, 0x007ad869) == 0u) {
        gp4::stdcall_<0x0046ae90, int>(GP4_GLOBAL(uint32_t, 0x00b1c7f0), 0x408, 0, 0);
    } else {
        gp4::Regs c = {};
        gp4::call_regs(0x00510037, c);
    }
}
GP4_IMPL(0x0051d1a8, FUN_0051d1a8, "cdecl() -> void; globals=fuzz:i32; emu=skip:win32 PeekMessageA")
