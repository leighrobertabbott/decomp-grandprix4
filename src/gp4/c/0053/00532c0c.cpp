#include <gp4/gp4.h>

// Opens the screen record 0x00827f9b: the dword at record +0x10 becomes [0x00824566] + 0x2e6 (a text id), then the
// screen runner 0x0053c8c8 runs with esi = the record (0x00527f80 is a bare ret and leaves the 0x2ff in eax
// alone). Registers and flags come back as the callee leaves them.
// FUNCTION: GP4 0x00532c0c
void __cdecl FUN_00532c0c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eax = 0x2ffu;
    gp4::call_regs(0x00527f80, c);
    c.esi = 0x00827f9bu;
    c.eax = static_cast<uint32_t>(GP4_GLOBAL(uint8_t, 0x00824566)) + 0x2e6u;
    GP4_FIELD(uint32_t, c.esi, 0x10) = c.eax;
    gp4::call_regs(0x0053c8c8, c);
    *r = c;
}
GP4_IMPL(0x00532c0c, FUN_00532c0c, "regs(ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846; gfields={0x00a562e9:u8{=0}}")
