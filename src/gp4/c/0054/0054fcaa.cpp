#include <gp4/gp4.h>

// `call 0x0053e202 ; call 0x00549d81 ; ret`: builds the dialog from the record in esi (0x0053e202), then
// runs 0x00549d81. The registers and flags each call leaves carry into the next and come back from the
// second call.
// FUNCTION: GP4 0x0054fcaa
void __cdecl FUN_0054fcaa(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0053e202, c);
    gp4::call_regs(0x00549d81, c);
    *r = c;
}
GP4_IMPL(0x0054fcaa, FUN_0054fcaa, "regs(esi:ptr[0x10]:{0:i32{=-1,0,5,0x20,0x100}, 4:i32{=-1,0,5,0x20,0x100}, 8:u32{=0,1,2,3,5,6,7}}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+list_00549db9")
