#include <gp4/gp4.h>
#include <gp4/flags.h>

// Shows the three-part notice once (guard byte [0x0083002a], re-entry returns at once with the flags of the guard
// compare): script text 0xa6a is expanded at 0x00823300, then the number 0x66 and the script text 0xa6b follow, then
// the entry eax (pushed and popped around the first part) as a number and the script text 0xa6c; the screen
// 0x0053c8c8 shows the record at 0x00828f20 and the guard is cleared. No register is saved: eax, ebx, edx, esi, edi
// and the flags are whatever the callees leave.
// FUNCTION: GP4 0x00541974
void __cdecl FUN_00541974(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t busy = GP4_GLOBAL(uint8_t, 0x0083002a);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(busy, 0u));
    if (busy == 0u) {
        GP4_GLOBAL(uint8_t, 0x0083002a) = 0xffu;
        const uint32_t saved = c.eax;
        c.edi = 0x00823300u;
        c.esi = 0x00000a6au;
        gp4::call_regs(0x0054d798, c);
        c.eax = 0x66u;
        gp4::call_regs(0x005419ca, c);
        c.esi = 0x00000a6bu;
        gp4::call_regs(0x0054d798, c);
        c.eax = saved;
        gp4::call_regs(0x005419ca, c);
        c.esi = 0x00000a6cu;
        gp4::call_regs(0x0054d798, c);
        c.esi = 0x00828f20u;
        gp4::call_regs(0x0053c8c8, c);
        GP4_GLOBAL(uint8_t, 0x0083002a) = 0u;
    }
    *r = c;
}
GP4_IMPL(0x00541974, FUN_00541974, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x008381ee*3/4:ptr[64]:layout=msgtxt_00536920, 0x00828f24:u32{=0xffffffff,0,1}, 0x00828f2c:u32[0..0x3ff], 0x00828f30:u32[0..0x3ff], 0x0082fffd:u8{=0}, 0x0083002a:u8{=0,0,0,0xff}, 0x00a562e9:u8{=0,1}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
