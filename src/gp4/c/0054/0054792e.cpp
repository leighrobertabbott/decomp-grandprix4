#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws a labelled number: the two values [0x00831a87] and [0x00831ad0] (eax / ebx) go to 0x0054cb7e, the text of
// id 0x282 is expanded into the scratch buffer 0x00823100 by the script interpreter 0x0054d798, the decimal digits of
// ([0x00822280] >> 1) + 1 are appended to it by 0x0054dad5 (bh = 0: no sign or padding), 0x0054cc96 is run with
// eax = 0x1f1f and the finished text is drawn with 0x0054d211. Registers and flags thread through the callees; the
// exit flags are 0x0054d211's.
// FUNCTION: GP4 0x0054792e
void __cdecl FUN_0054792e(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.ebx = GP4_GLOBAL(uint32_t, 0x00831ad0);
    c.eax = GP4_GLOBAL(uint32_t, 0x00831a87);
    gp4::call_regs(0x0054cb7e, c);
    c.edi = 0x00823100u;
    c.esi = 0x00000282u;
    gp4::call_regs(0x0054d798, c);
    c.eax = (GP4_GLOBAL(uint32_t, 0x00822280) >> 1) + 1u;
    c.ebx = c.ebx & 0xffff00ffu;
    gp4::call_regs(0x0054dad5, c);
    c.eax = 0x1f1fu;
    gp4::call_regs(0x0054cc96, c);
    c.esi = 0x00823100u;
    gp4::call_regs(0x0054d211, c);
    *r = c;
}
GP4_IMPL(0x0054792e, FUN_0054792e, "regs(ecx:u32, edx:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798; gfields={0x0083624e:ptr[0x40]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}}")
