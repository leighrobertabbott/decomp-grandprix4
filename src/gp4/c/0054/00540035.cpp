#include <gp4/gp4.h>

// Menu state change: runs handler 3 of the dispatcher 0x005403ca (al = 3, ebx = [0x00ae6b64], edx = 0),
// sets the mode byte [0x007ab020] to 4, runs 0x0053f6d6 and falls into the empty routine 0x00540053 (a
// bare `ret`). The registers and flags each routine leaves carry into the next.
// FUNCTION: GP4 0x00540035
void __cdecl FUN_00540035(gp4::Regs* r) {
    r->eax = (r->eax & 0xffffff00u) | 3u;
    r->ebx = GP4_GLOBAL(uint32_t, 0x00ae6b64);
    r->edx = 0u;
    gp4::call_regs(0x005403ca, *r);
    GP4_GLOBAL(uint8_t, 0x007ab020) = 4u;
    gp4::call_regs(0x0053f6d6, *r);
    gp4::call_regs(0x00540053, *r);
}
GP4_IMPL(0x00540035, FUN_00540035, "regs(eax:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32")
