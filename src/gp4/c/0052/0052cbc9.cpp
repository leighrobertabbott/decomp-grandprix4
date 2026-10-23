#include <gp4/gp4.h>
#include <gp4/flags.h>

// One helper per call site so the compiler keeps both call addresses as written.
static __declspec(noinline) void RunMenuBare(gp4::Regs& c) {
    gp4::call_regs(0x0052ccae, c);
}
static __declspec(noinline) void RunMenuLatched(gp4::Regs& c) {
    gp4::call_regs(0x0052ccae, c);
}

// Menu entry: the link mode byte 0x007aafd3 = 0xff (in-race menu) runs the race menu loop 0x0052cbef; otherwise the
// frontend menu 0x0052ccae runs (the original calls it from two sites, split on the byte 0x007ab020 == 0).
// Registers and flags come back as the callee leaves them.
// FUNCTION: GP4 0x0052cbc9
void __cdecl FUN_0052cbc9(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        gp4::call_regs(0x0052cbef, c);
    } else {
        const uint32_t sel = GP4_GLOBAL(uint8_t, 0x007ab020);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(sel, 0u));
        if (sel == 0u) {
            RunMenuBare(c);
        } else {
            RunMenuLatched(c);
        }
    }
    *r = c;
}
GP4_IMPL(0x0052cbc9, FUN_0052cbc9, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+menu_0084300a+mitems_0053ddbb+save_0053ddbb+script_all_00835846+mode_007aafd3; gfields={0x007ab020:u8{0,1}}; emu=skip:win32 PeekMessageA")
