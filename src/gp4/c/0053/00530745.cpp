#include <gp4/gp4.h>
#include <gp4/flags.h>

// Selects a record: ebx = 0x007ad810, ecx = 4, 0x0054b6ff, dl = 0x1b, 0x0054b10c; unless that returned
// CF = 1 or the byte [0x007ab1a0] is 0xff, 0x00531803 picks the current record (ebx = its address) and
// the dword [0x007ad810] is stored in dword +0x18 of it. Registers and flags thread through the callees.
// FUNCTION: GP4 0x00530745
void __cdecl FUN_00530745(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.ebx = 0x007ad810u;
    c.ecx = 4u;
    gp4::call_regs(0x0054b6ff, c);
    c.edx = (c.edx & 0xffffff00u) | 0x1bu;
    gp4::call_regs(0x0054b10c, c);
    if ((c.eflags & gp4::flags::CF) == 0u) {
        const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007ab1a0);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
        if (mode != 0xffu) {
            gp4::call_regs(0x00531803, c);
            c.eax = GP4_GLOBAL(uint32_t, 0x007ad810);
            GP4_FIELD(uint32_t, c.ebx, 0x18) = c.eax;
        }
    }
    *r = c;
}
GP4_IMPL(0x00530745, FUN_00530745, "regs(eax:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=sel_00531859; gfields={0x007aafd3:u8{=0xff}, 0x007ab1a0:u8{=0xff,0,1,2}}; emu=skip:win32 PeekMessageA")
