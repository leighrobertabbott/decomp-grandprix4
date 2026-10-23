#include <gp4/gp4.h>
#include <gp4/flags.h>

// Rebuilds the view rotation tables when the two angle words [0x008911f6] / [0x008911f8] differ from
// the copies [0x008911fe] / [0x00891200] kept from the last rebuild: the copies are updated and the
// four routines 0x0051ebc5 (table lookups), 0x0051ec8d (rotation matrix), 0x00559186 (1/cos) and
// 0x005524d5 (direction cosines) run. The low words of eax / edx carry the two angles; their upper
// halves are kept. The flags are those of the last compare when nothing changed, else those the last
// routine leaves.
// FUNCTION: GP4 0x00553f31
void __cdecl FUN_00553f31(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint16_t yaw = GP4_GLOBAL(uint16_t, 0x008911f6);
    const uint16_t pitch = GP4_GLOBAL(uint16_t, 0x008911f8);
    c.eax = (c.eax & 0xffff0000u) | yaw;
    c.edx = (c.edx & 0xffff0000u) | pitch;

    const uint16_t lastYaw = GP4_GLOBAL(uint16_t, 0x008911fe);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(yaw, lastYaw));
    bool changed = (yaw != lastYaw);
    if (!changed) {
        const uint16_t lastPitch = GP4_GLOBAL(uint16_t, 0x00891200);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(pitch, lastPitch));
        changed = (pitch != lastPitch);
    }
    if (changed) {
        GP4_GLOBAL(uint16_t, 0x008911fe) = yaw;
        GP4_GLOBAL(uint16_t, 0x00891200) = pitch;
        gp4::call_regs(0x0051ebc5, c);
        gp4::call_regs(0x0051ec8d, c);
        gp4::call_regs(0x00559186, c);
        gp4::call_regs(0x005524d5, c);
    }
    *r = c;
}
GP4_IMPL(0x00553f31, FUN_00553f31, "regs(eax:u32, edx:u32, ebp:u32) -> (eax, edx, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x008911f6:u16{=0,0x4000,0x8000,0x1234}, 0x008911fe:u16{=0,0x4000,0x8000,0x1234}, 0x008911f8:u16{=0x10,0x123,0x3ffc,0x4000}, 0x00891200:u16{=0x10,0x123,0x3ffc,0x4000}}")
