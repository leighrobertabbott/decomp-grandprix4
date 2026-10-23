#include <gp4/gp4.h>
#include <gp4/flags.h>

// Runs a screen step: decrements the byte [0x0082fd6c], runs 0x0054eb33 (eax = 7), 0x0054eb70 and the
// screen 0x0054b212, then compares the words [0x007a93ce] and [0x007a93cc]. When they are equal it runs
// 0x005357cd and 0x0052cbef and returns with CF clear; otherwise it runs 0x0054bae4 and returns with CF
// set. Registers and flags thread through the callees; ax holds the first word at the comparison.
// FUNCTION: GP4 0x005356b2
void __cdecl FUN_005356b2(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t counter = GP4_GLOBAL(uint8_t, 0x0082fd6c);
    GP4_GLOBAL(uint8_t, 0x0082fd6c) = static_cast<uint8_t>(counter - 1u);
    c.eflags = gp4::flags::merge(
        c.eflags, (gp4::flags::sub(counter, 1u, 8) & ~static_cast<uint32_t>(gp4::flags::CF)) |
                      (c.eflags & gp4::flags::CF));
    c.eax = 7u;
    gp4::call_regs(0x0054eb33, c);
    gp4::call_regs(0x0054eb70, c);
    gp4::call_regs(0x0054b212, c);

    const uint32_t first = GP4_GLOBAL(uint16_t, 0x007a93ce);
    const uint32_t second = GP4_GLOBAL(uint16_t, 0x007a93cc);
    c.eax = (c.eax & 0xffff0000u) | first;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(first, second));
    if (first != second) {
        gp4::call_regs(0x0054bae4, c);
        c.eflags |= gp4::flags::CF;
    } else {
        gp4::call_regs(0x005357cd, c);
        gp4::call_regs(0x0052cbef, c);
        c.eflags &= ~static_cast<uint32_t>(gp4::flags::CF);
    }
    *r = c;
}
GP4_IMPL(0x005356b2, FUN_005356b2, "regs(ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_0054eaf7+links_0054eaf7+tail_0054eb10+case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+list_00549db9+pool_00549db9; gfields={0x00a562e9:u8{=0,1}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x007a93ce:u16{=0,1,2}, 0x007a93cc:u16{=0,1,2}}; emu=skip:win32 PeekMessageA")
