#include <gp4/gp4.h>

// `call 0x0053c8fa ; ret`: the menu opener runs with the registers the caller left (esi = the menu
// header, edi = the parent record, dl = the open mode); registers and flags come back from it.
// FUNCTION: GP4 0x0054fca4
void __cdecl FUN_0054fca4(gp4::Regs* r) {
    gp4::call_regs(0x0053c8fa, *r);
}
GP4_IMPL(0x0054fca4, FUN_0054fca4, "regs(edx:u32, esi:u32{=0x0084d602,0x0084d2aa,0x0084ca00,0x00847d3b,0x0084ad3c,0x0084ae00}, edi:ptr[0x40]:bytes) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32")
