#include <gp4/gp4.h>
#include <gp4/flags.h>

// Frame-start housekeeping: calls the zero-returning 0x004a60c0, the device poll 0x004a6010 (pumps
// messages, tests the Direct3D device), stores the colour/level value 0x0040c544 << 6 into [0x0065f060]
// and calls 0x004a60c0 again. pushal/popal keep every register; the flags are those of the closing
// `xor eax, eax` inside 0x004a60c0.
// FUNCTION: GP4 0x00510037
void __cdecl FUN_00510037(gp4::Regs* r) {
    gp4::cdecl_<0x004a60c0, int>();
    gp4::cdecl_<0x004a6010, int>();
    const uint32_t value = static_cast<uint32_t>(gp4::cdecl_<0x0040c544, int>());
    GP4_GLOBAL(uint32_t, 0x0065f060) = value << 6;
    gp4::cdecl_<0x004a60c0, int>();
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(0u));
}
GP4_IMPL(0x00510037, FUN_00510037, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
