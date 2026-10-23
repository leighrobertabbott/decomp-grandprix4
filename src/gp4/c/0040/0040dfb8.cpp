// lead v7 -> v8: replay-only budget replay_maxinsn=20000000 for the real states of c4+c5; generated cases keep the default budget
#include <gp4/gp4.h>

// FUNCTION: GP4 0x0040dfb8
// pushal ... popal wrapper around a fixed sequence of routines (one simulation frame): the
// registers flow from one routine to the next (nothing is saved in between); popal then
// restores them all, and the flags that escape are those the last routine (0x00443d5e) left.
// Byte 0x007c2ea9 == 0x80 selects 0x0040df1c + 0x00443d35, otherwise 0x0040df63 runs.
// Spec: grid slots +0xfd of cars 0/1 are 18..19 so that 0x0043207c (grid start [0x866f08] + 3 records per
// slot) lands inside the synthetic track of grid_00408d6d (grid start 54 records before records 0..11).
void __cdecl FUN_0040dfb8(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0040860a, c);
    gp4::call_regs(0x00412772, c);
    if (GP4_GLOBAL(uint8_t, 0x007c2ea9) != 0x80) {
        gp4::call_regs(0x0040df63, c);
    } else {
        gp4::call_regs(0x0040df1c, c);
        gp4::call_regs(0x00443d35, c);
    }
    gp4::call_regs(0x0040dfe9, c);
    gp4::call_regs(0x00443d5e, c);
    // popal does not restore the flags
    r->eflags = (r->eflags & ~0x8d5u) | (c.eflags & 0x8d5u);
}
GP4_IMPL(0x0040dfb8, FUN_0040dfb8, "regs() -> (cf, pf, af, zf, sf, of); cases=24; maxinsn=80000000; wall=3600; globals=layout=setup_007adb54+trackgeo_008943a0+tbl_00868598+state_0040d8a5+state_0041104f+flag_007a97a0+cars_0066fef0+list_0066fe3c+lanes_0040da62+pend_0040daeb+state_00412af5+state_00403800+div_00403bb6+state_0040f629+ranges_004322a6+state_0040705f+frac_0040705f+state_00406b0a+ring_00406ac7+bounds_00406a57+ring_00405a12+links_00405a12+pit_00406dbb+state_0040759e+trackfar_008943a0+segflag_004381ab+ctl_007ab548+ctl_007ab590+carst_0040f6d0+carf_00410d04+state_004059ef+state_004094e3+trk_007ad894+circ_007adb50+lvl_007adb86+codes_0043ba12+wheel_00410a1c+state_0066d8c0+words_0062d210+state_0042595c+carno_0066ff6c+state_0040f112+gain_00408790+state_004087aa+div_0060138c+state_0040860a+state_00405f77+levels_006f2cc4+tbl_0066d94c+state_0043c1ba+state_0043c31b+state_0043ca8b+state_0043c4d9+tabs_0043ced2+state_00411109+scale_0066ec60+keys_00408c3e+state_00431ffb+start_004098fd+pick_00443148+mode_004430d1+grid_00408d6d+order_00675958+search_0066d82c+state_004121c7+state_004120e4+state_00411f9f+state_004123a6+frac_00624790+state_00416708+state_0040dfe9+flags_00408f7b+lap_0043b482+state_0044334d+state_004320f2+neg22_00520023; gfields={0x007c2ea9:u8{=0x80,0}, 0x00601d68:i32[0x100000..0x7fffffff], 0x00601d8c*4/4:i32[16..32000], 0x0066ffed:u8{=18,19}, 0x00670409:u8{=18,19}}; replay_maxinsn=20000000")
