#include <gp4/gp4.h>

// Builds a message text in the shared buffer 0x00823300 from the texts 0xa6a, 0xa6b and 0xa6c (script
// interpreter 0x0054d798, esi = text id, edi = destination cursor) with the two 16-bit values
// [0x007a93cc] and [0x007a93ce] formatted between them by 0x00535735, then shows the message record
// at 0x00828f20 with 0x0053c8c8. Registers and flags thread through the callees.
// FUNCTION: GP4 0x005356ef
void __cdecl FUN_005356ef(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.edi = 0x00823300u;
    c.esi = 0x0a6au;
    gp4::call_regs(0x0054d798, c);
    c.eax = GP4_GLOBAL(uint16_t, 0x007a93cc);
    gp4::call_regs(0x00535735, c);
    c.esi = 0x0a6bu;
    gp4::call_regs(0x0054d798, c);
    c.eax = GP4_GLOBAL(uint16_t, 0x007a93ce);
    gp4::call_regs(0x00535735, c);
    c.esi = 0x0a6cu;
    gp4::call_regs(0x0054d798, c);
    c.esi = 0x00828f20u;
    gp4::call_regs(0x0053c8c8, c);
    *r = c;
}
GP4_IMPL(0x005356ef, FUN_005356ef, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846; gfields={0x00a562e9:u8{=0}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x00828f24:u32{=0xffffffff,0,1}, 0x00828f2c:u32[0..0x3ff], 0x00828f30:u32[0..0x3ff]}")
