#include <gp4/gp4.h>
#include <gp4/flags.h>

// Opens a file by name through the dispatcher 0x00531f9c (command 0x3b, the name in esi, every other
// register as the caller left it). The status byte 0x007a93e6 is cleared around the call and put back
// afterwards. When the dispatcher leaves it at 0xff the open failed: nothing else changes and the routine
// returns with CF set (flags of the `cmp byte [0x7a93e6], 0xff`, then `stc`). Otherwise the dispatcher's
// eax is stored in 0x009e7d3c, the debug-message routine 0x0046b7f0 is called with the name and CF is
// cleared. pushal/popal restore every register; the arithmetic flags besides CF are those the last flag
// writer left (for success the closing `add esp, 0x8c` of 0x0046b7f0, a function of the stack pointer).
// FUNCTION: GP4 0x0051cf63
void __cdecl FUN_0051cf63(gp4::Regs* r) {
    const uint32_t name = r->eax;
    const uint8_t saved = GP4_GLOBAL(uint8_t, 0x007a93e6);
    GP4_GLOBAL(uint8_t, 0x007a93e6) = 0u;

    gp4::Regs callee = *r;
    callee.st_in = 0;
    callee.st_out = 0;
    callee.eax = 0x3bu;
    callee.esi = name;
    gp4::call_regs(0x00531f9c, callee);

    if (GP4_GLOBAL(uint8_t, 0x007a93e6) == 0xffu) {
        GP4_GLOBAL(uint8_t, 0x007a93e6) = saved;
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(0xffu, 0xffu) | gp4::flags::CF);
        return;
    }

    GP4_GLOBAL(uint32_t, 0x009e7d3c) = callee.eax;
    gp4::stdcall_<0x0046b7f0, int>(name);
    GP4_GLOBAL(uint8_t, 0x007a93e6) = saved;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::AF);
}
GP4_IMPL(0x0051cf63, FUN_0051cf63, "regs(eax:ptr[0x40]:bytes, edx:ptr[0x400]:bytes) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32")
