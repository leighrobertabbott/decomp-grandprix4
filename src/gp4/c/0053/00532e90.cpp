#include <gp4/gp4.h>

// Tail wrapper: `call 0x0053832b ; ret`. Cached temp-file write, all register inputs and
// results pass straight through.
// FUNCTION: GP4 0x00532e90
void __cdecl FUN_00532e90(gp4::Regs* r) {
    gp4::call_regs(0x0053832b, *r);
}
GP4_IMPL(0x00532e90, FUN_00532e90, "regs(eax:u32, ecx:u32[0..0x200], edx:u32{0xffffffff,0,1}, esi:ptr[0x200]:bytes, edi:u32[0..0x400]) -> (eax, ecx, edx, esi, edi, cf, pf, af, zf, sf, of); globals=layout=cache_0053832b")
