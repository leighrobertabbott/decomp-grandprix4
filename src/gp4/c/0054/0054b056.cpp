#include <gp4/gp4.h>
#include <gp4/flags.h>

// Link-mode poll loop. When the link mode byte [0x007aafd3] is 0xff and the carry test 0x0054b094 reports
// pending input (CF = 1), the record 0x008334a7 is pushed with 0x0054faff (al = 1: a dialog record, built
// by 0x0054fcaa from the dwords +0, +4, +8); then, as long as the mode is still 0xff and the test still
// reports CF = 1, 0x0054ac83 and 0x0054a2c3 run; the record is popped with 0x0054fb87 at the end.
// `jb`/`jae` are taken on the carry of the `cmp byte, 0xff` and of the test; one register block is
// threaded through every call, so registers and flags are those of the last callee (the final compare
// when the loop is left on the mode byte).
// FUNCTION: GP4 0x0054b056
void __cdecl FUN_0054b056(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    uint32_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode < 0xffu) {
        *r = c;
        return;
    }
    gp4::call_regs(0x0054b094, c);
    if ((c.eflags & gp4::flags::CF) == 0u) {
        *r = c;
        return;
    }
    c.esi = 0x008334a7u;
    c.eax = (c.eax & 0xffffff00u) | 1u;
    gp4::call_regs(0x0054faff, c);
    for (;;) {
        mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
        if (mode < 0xffu) {
            break;
        }
        gp4::call_regs(0x0054b094, c);
        if ((c.eflags & gp4::flags::CF) == 0u) {
            break;
        }
        gp4::call_regs(0x0054ac83, c);
        gp4::call_regs(0x0054a2c3, c);
    }
    gp4::call_regs(0x0054fb87, c);
    *r = c;
}
GP4_IMPL(0x0054b056, FUN_0054b056, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+script_0054d798+list_00549db9; gfields={0x007aafd3:u8{=0,0xff,0xff,0x80}, 0x007aafe0:u8{=0,0xff,5}, 0x007aafe1:u8{=0,0xff,0xff}, 0x008334a7:i32{=-1,0,5,0x20,0x100}, 0x008334ab:i32{=-1,0,5,0x20,0x100}, 0x008334af:u32{=0,1,2,3,5,6,7}}; emu=skip:win32 PeekMessageA")
