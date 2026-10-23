#include <gp4/gp4.h>
#include <gp4/flags.h>

// Loads eax = the smaller (unsigned 16-bit) of the words at 0x007c2e9c and 0x007c2e96, builds and draws the
// status line for that number from the text scripts in the buffer at 0x823100 (0x00545b6a). Registers and
// flags come back from the callee. Twin of 0x0053b554.
// FUNCTION: GP4 0x00545b4e
void __cdecl FUN_00545b4e(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    uint32_t value = GP4_GLOBAL(uint16_t, 0x007c2e9c);
    const uint32_t limit = GP4_GLOBAL(uint16_t, 0x007c2e96);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(value, limit));
    if (value > limit) {
        value = limit;
    }
    c.eax = value;
    gp4::call_regs(0x00545b6a, c);
    *r = c;
}
GP4_IMPL(0x00545b4e, FUN_00545b4e, "regs(ebx:u32, ecx:u32, edx:u32, esi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846+surf_0054654a; emu=skip:win32 TextOutA")
