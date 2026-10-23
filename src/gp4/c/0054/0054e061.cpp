#include <gp4/gp4.h>
#include <gp4/flags.h>

// Text-edit refresh: loads the dialog state saved by 0x0054dcad (edi = [0x838c14], ebx = [0x838c18],
// eax = [0x838c1c], ebp = [0x838c20], ecx = [0x838c24]) and runs the four steps with that register
// file: the list insert 0x00549db9, 0x00531b3d, the text-edit scan 0x0054e093 and 0x00549e2c.
// Registers and flags come back as the last step leaves them.
// FUNCTION: GP4 0x0054e061
void __cdecl FUN_0054e061(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.edi = GP4_GLOBAL(uint32_t, 0x00838c14);
    c.ebx = GP4_GLOBAL(uint32_t, 0x00838c18);
    c.eax = GP4_GLOBAL(uint32_t, 0x00838c1c);
    c.ebp = GP4_GLOBAL(uint32_t, 0x00838c20);
    c.ecx = GP4_GLOBAL(uint32_t, 0x00838c24);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x00531b3d, c);
    gp4::call_regs(0x0054e093, c);
    gp4::call_regs(0x00549e2c, c);
    *r = c;
}
GP4_IMPL(0x0054e061, FUN_0054e061, "regs(edx:u32, esi:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=text_0054e12a+log_004fd730+list_00549db9; gfields={0x00838c14:ptr[0x10]:u32{=0xa20000,0xa20004,0xa20010,0xa20020,0xa20030}}; emu=skip:win32 PeekMessageA")
