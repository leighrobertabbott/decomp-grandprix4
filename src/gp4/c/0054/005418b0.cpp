#include <gp4/gp4.h>
#include <gp4/flags.h>

// Runs the screen test 0x005419d7 and returns a carry flag: clear when it left ZF clear; with ZF set it
// runs 0x0054032a and returns CF = (dword [0x830840] != 0) with the other flags of
// `cmp dword [0x830840], 0`. Registers come back as 0x0054032a leaves them.
// FUNCTION: GP4 0x005418b0
void __cdecl FUN_005418b0(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x005419d7, c);
    if ((c.eflags & gp4::flags::ZF) == 0u) {
        c.eflags &= ~static_cast<uint32_t>(gp4::flags::CF);
    } else {
        gp4::call_regs(0x0054032a, c);
        const uint32_t value = GP4_GLOBAL(uint32_t, 0x00830840);
        const uint32_t carry = (value != 0u) ? 1u : 0u;
        c.eflags = gp4::flags::merge(c.eflags, (gp4::flags::sub32(value, 0u) & ~gp4::flags::CF) | carry);
    }
    *r = c;
}
GP4_IMPL(0x005418b0, FUN_005418b0, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00830840:u32{=0,1,5}, 0x007ab020:u8{=0,1,2,3}}")
