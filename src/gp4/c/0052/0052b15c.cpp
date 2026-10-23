#include <gp4/gp4.h>
#include <gp4/flags.h>

// Runs the option-text parser 0x0052b186 on the text buffer 0x0081d390 (esi) with the seen-word mask
// [0x0081d418] cleared, and returns 1 when it left no error ([0x0081d420] == 0), else 0. esi and the other
// registers come back as the parser leaves them; the flags are those of `cmp byte [0x0081d420], 0`.
// FUNCTION: GP4 0x0052b15c
void __cdecl FUN_0052b15c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(uint8_t, 0x0081d390)));
    GP4_GLOBAL(uint32_t, 0x0081d418) = 0u;
    gp4::call_regs(0x0052b186, c);

    const uint8_t failed = GP4_GLOBAL(uint8_t, 0x0081d420);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(failed, 0u));
    c.eax = (failed != 0u) ? 0u : 1u;
    *r = c;
}
GP4_IMPL(0x0052b15c, FUN_0052b15c, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=script_all_00835846; gfields={0x0081d390*128/1:u8{0x61,0x62,0x63,0x61,0x62,0x63,0x20,0x20,0,0x0d,0x3a}, 0x0081d421:u8{0,1}, 0x0081d478:u32{=0x515b65,0x52b302,0x52b310}, 0x0081d47c:ptr[8]:layout=kw_0052b2c0, 0x0081d480*4/8:u32{=0x515b65,0x52b302,0x52b310,0}, 0x0081d484*4/8:ptr[8]:layout=kw_0052b2c0, 0x0081d4a0:u32{=0}, 0x0081d5f9*64/1:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}}")
