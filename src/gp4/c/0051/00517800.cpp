#include <gp4/gp4.h>

// Same pushal wrapper as 0x0051782b (element 9 of group 0xc) behind a mode check: unless the byte
// [0x007c2e82] is 0xff it loads edi = [0x00874ee4], ebx = 9, ebp = 0xc, eax = 0, edx = 0 and runs the
// 2-D overlay element draw gate 0x0051d25e inside pushal/popal. Every register is the caller's again;
// the only caller (0x005235a2) tests [0x7aafd4] right after, so the flags are dead and this is modelled
// as a plain call with no return value.
// FUNCTION: GP4 0x00517800
void __cdecl FUN_00517800() {
    if (GP4_GLOBAL(uint8_t, 0x007c2e82) != 0xffu) {
        gp4::Regs c = {};
        c.edi = GP4_GLOBAL(uint32_t, 0x00874ee4);
        c.ebx = 9u;
        c.ebp = 0xcu;
        c.eax = 0u;
        c.edx = 0u;
        gp4::call_regs(0x0051d25e, c);
    }
}
GP4_IMPL(0x00517800, FUN_00517800, "cdecl() -> void; globals=layout=gfx_0051d1df; gfields={0x007c2e82:u8{0xff,0xff,0,1}}")
