#include <gp4/gp4.h>

// Entry of the text-edit dialog: saves the caller's edi / ebx / eax / ebp / ecx in the dialog state
// (0x00838c14 / 18 / 1c / 20 / 24), clears the busy bytes 0x0082fd46/47, then runs 0x0054dd4a (reset),
// the dialog loop 0x0054dcfd and, after clearing 0x00838c29, the final redraw 0x0054e061 with the live
// registers and flags passed from one callee to the next, and finally sets 0x0082fd46/47 = 0xff.
// FUNCTION: GP4 0x0054dcad
void __cdecl FUN_0054dcad(gp4::Regs* r) {
    const uint32_t eax = r->eax;
    const uint32_t ebx = r->ebx;
    const uint32_t ecx = r->ecx;
    const uint32_t ebp = r->ebp;
    const uint32_t edi = r->edi;

    GP4_GLOBAL(uint32_t, 0x00838c18) = ebx;
    GP4_GLOBAL(uint32_t, 0x00838c1c) = eax;
    GP4_GLOBAL(uint32_t, 0x00838c20) = ebp;
    GP4_GLOBAL(uint32_t, 0x00838c24) = ecx;
    GP4_GLOBAL(uint32_t, 0x00838c14) = edi;
    GP4_GLOBAL(uint8_t, 0x0082fd46) = 0;
    GP4_GLOBAL(uint8_t, 0x0082fd47) = 0;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054dd4a, c);
    gp4::call_regs(0x0054dcfd, c);
    GP4_GLOBAL(uint8_t, 0x00838c29) = 0;
    gp4::call_regs(0x0054e061, c);
    GP4_GLOBAL(uint8_t, 0x0082fd46) = 0xff;
    GP4_GLOBAL(uint8_t, 0x0082fd47) = 0xff;

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x0054dcad, FUN_0054dcad, "regs(eax:u32, ebp:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:ptr[0x10]:u32{=0xa20000,0xa20004,0xa20010,0xa20020,0xa20030}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=text_0054e12a+log_004fd730+list_00549db9; emu=skip:win32 PeekMessageA")
