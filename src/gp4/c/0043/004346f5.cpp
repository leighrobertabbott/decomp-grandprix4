#include <gp4/gp4.h>

// FUNCTION: GP4 0x004346f5
// `call 0x0043b5d6 ; call 0x00430ddd ; ret`: re-sorts the record index list at 0x0066fe3c
// (bubble pass by key), then runs the per-record update over the sorted list. Registers and
// flags come straight back from the second call. ebp (and the untouched halves of the other
// registers) pass through both callees, so every GPR is a declared input.
void __cdecl FUN_004346f5(gp4::Regs* r) {
    gp4::call_regs(0x0043b5d6, *r);
    gp4::call_regs(0x00430ddd, *r);
}
GP4_IMPL(0x004346f5, FUN_004346f5, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:u32, edi:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=state_00431456")
