#include <gp4/gp4.h>
#include <gp4/flags.h>

// Frame item wrapper: 0x00504d20 (`mov eax, [0xa6fe68] ; test eax, eax ; setne al`) decides the base value, then
// the record at esi is queued by 0x0054e8e7 with edx = 0xe2 when the answer is nonzero, else 0xe5. One register
// block is threaded through both calls; the flags between them are those of `or eax, eax`, and everything
// comes back from 0x0054e8e7.
// FUNCTION: GP4 0x0054e88f
void __cdecl FUN_0054e88f(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x00504d20, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
    c.edx = (c.eax != 0u) ? 0xe2u : 0xe5u;
    gp4::call_regs(0x0054e8e7, c);
    *r = c;
}
GP4_IMPL(0x0054e88f, FUN_0054e88f, "regs(esi:ptr[0x40]:layout=item_0054e8e7, ebx:u32, ecx:u32, ebp:u32) -> (eax, ebx, ecx, edx, ebp, cf, pf, af, zf, sf, of); globals=layout=list_00549db9+pool_00549db9+item_0054e8e7; gfields={0x00a6fe68:u32{=0,0,1,0x100,0xffffffff}}")
