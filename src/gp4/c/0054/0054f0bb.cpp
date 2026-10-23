#include <gp4/gp4.h>
#include <gp4/flags.h>

// Runs the circuit-entry menu on the item chain at 0x008429b0. The item flag walk 0x0053e4db is run with
// eax = 0x00ffff80 ^ (0x80 << ([0x007ad894] & 31)) (ebx holds the shifted bit, ecx the shift count), the
// item's byte +0xd is set to 1 first and its dword +0x14 (the caption id, 0x614) is stored before the menu
// loop 0x0054f1a1 runs; its answer (eax) is kept across the second walk 0x0053e4db with eax = 0. Registers
// and flags thread through the callees.
// FUNCTION: GP4 0x0054f0bb
void __cdecl FUN_0054f0bb(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.ecx = GP4_GLOBAL(uint32_t, 0x007ad894);
    c.eax = 0x00ffff80u;
    c.ebx = 0x80u << (c.ecx & 31u);
    c.eax ^= c.ebx;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
    c.esi = 0x008429b0u;
    GP4_FIELD(uint8_t, c.esi, 0xd) = 1u;
    gp4::call_regs(0x0053e4db, c);
    c.eax = 0x614u;
    GP4_FIELD(uint32_t, c.esi, 0x14) = c.eax;
    gp4::call_regs(0x0054f1a1, c);

    const uint32_t answer = c.eax;
    c.eax = 0u;
    c.esi = 0x008429b0u;
    gp4::call_regs(0x0053e4db, c);
    c.eax = answer;
    *r = c;
}
GP4_IMPL(0x0054f0bb, FUN_0054f0bb, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=case_0054fd4d+anim_0052822a+cells_00527eae+surfcopy_00549d55+frame_0082fd70+trk_007ad894+script_all_00835846+items_0054d7c0+textout_0054d211+pool_005389b9+pool_0054f5e9; emu=skip:win32 PeekMessageA")
