#include <gp4/gp4.h>
#include <gp4/flags.h>

// `call 0x0054c16f ; call 0x0054c1a4 ; ret`: expands the menu text scripts (0x74d..0x750, 0x62d..0x630) and then
// the two session-name scripts (0xb8c, 0xb8d). The registers and flags each call leaves carry into the next
// and come back from the second call.
// FUNCTION: GP4 0x0054c164
void __cdecl FUN_0054c164(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054c16f, c);
    gp4::call_regs(0x0054c1a4, c);
    *r = c;
}
GP4_IMPL(0x0054c164, FUN_0054c164, "regs(eax:u32, ebx:u32, edx:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+script_0054c16f; gfields={0x00838676*2/4:ptr[0x40]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}}")
