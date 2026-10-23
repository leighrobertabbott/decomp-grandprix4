#include <gp4/gp4.h>
#include <gp4/flags.h>

// Per-frame update of the pit/menu hint overlay (esi = the selected car record [0x00679d30]). When bit 2 of the car
// record byte +0x83 is set the overlay element group 0x0051782b is drawn. Unless the guard byte [0x0088ff45] is 0xff,
// the key bit 0x2d of the wanted-key bitmap (0x00510e04) decides: a clear bit drops bit 7 of [0x0088ff44] and keeps
// the timer; a set bit starts a new hint only while bit 7 of [0x0088ff44] is clear (then it toggles bit 7 of
// [0x007ad88e], sets bit 7 of [0x0088ff44] and clears the state block with 0x00525a63) and otherwise keeps the
// timer. A new hint (or the guard 0xff) sets the timer [0x0088ff40] = race clock [0x0066d814] + 3000. While the timer is
// nonzero the overlay element is drawn (0x0051784d), the guard is cleared and, once the clock has reached the timer
// (clock - timer >= 0), the timer is reset and the byte [0x006f3b7c] is set to 0xff. esi and ecx (cl = the key-bit
// result) are left changed; the flags are those of the last flag writer on the path taken.
// FUNCTION: GP4 0x00517d80
void __cdecl FUN_00517d80(gp4::Regs* r) {
    const uint32_t car = GP4_GLOBAL(uint32_t, 0x00679d30);
    r->esi = car;

    const uint32_t carFlags = GP4_FIELD(uint8_t, car, 0x83) & 4u;
    uint32_t f = gp4::flags::logic8(carFlags);
    if (carFlags != 0u) {
        gp4::cdecl_<0x0051782b, void>();
    }

    uint32_t ecx = r->ecx;
    const uint8_t guard = GP4_GLOBAL(uint8_t, 0x0088ff45);
    f = gp4::flags::sub8(guard, 0xffu);
    bool restart = true;
    if (guard != 0xffu) {
        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.st_xin_mask = 0;
        c.st_xout_mask = 0;
        c.ecx = (ecx & 0xffffff00u) | 0x2du;
        c.eflags = gp4::flags::merge(r->eflags, f);
        gp4::call_regs(0x00510e04, c);
        ecx = c.ecx;
        f = c.eflags;
        if ((ecx & 0xffu) != 0u) {
            GP4_GLOBAL(uint8_t, 0x0088ff44) = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0088ff44) & 0x7fu);
            ecx |= 0x80u;
            f = gp4::flags::logic8(ecx & 0xffu);
            restart = false;
        } else {
            const uint8_t held = GP4_GLOBAL(uint8_t, 0x0088ff44);
            f = gp4::flags::logic8(held & 0x80u);
            if ((held & 0x80u) != 0u) {
                restart = false;
            } else {
                GP4_GLOBAL(uint8_t, 0x007ad88e) = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x007ad88e) ^ 0x80u);
                GP4_GLOBAL(uint8_t, 0x0088ff44) = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0088ff44) | 0x80u);
                ecx &= 0xffffff00u;
                f = gp4::flags::logic8(0u);
                gp4::cdecl_<0x00525a63, void>();
            }
        }
    }
    if (restart) {
        const uint32_t clock = GP4_GLOBAL(uint32_t, 0x0066d814);
        GP4_GLOBAL(uint32_t, 0x0088ff40) = clock;
        GP4_GLOBAL(uint32_t, 0x0088ff40) += 0xbb8u;
        f = gp4::flags::add32(clock, 0xbb8u);
    }

    uint32_t timer = GP4_GLOBAL(uint32_t, 0x0088ff40);
    f = gp4::flags::logic32(timer);
    if (timer != 0u) {
        gp4::Regs d = *r;
        d.st_in = 0;
        d.st_out = 0;
        d.st_xin_mask = 0;
        d.st_xout_mask = 0;
        d.eflags = gp4::flags::merge(r->eflags, f);
        gp4::call_regs(0x0051784d, d);
        f = d.eflags;
        GP4_GLOBAL(uint8_t, 0x0088ff45) = 0u;
        timer = GP4_GLOBAL(uint32_t, 0x0088ff40);
        f = gp4::flags::logic32(timer);
        if (timer != 0u) {
            const uint32_t negated = 0u - timer;
            const uint32_t clock = GP4_GLOBAL(uint32_t, 0x0066d814);
            const uint32_t diff = negated + clock;
            f = gp4::flags::add32(negated, clock);
            if ((diff & 0x80000000u) == 0u) {
                GP4_GLOBAL(uint32_t, 0x0088ff40) = 0u;
                GP4_GLOBAL(uint8_t, 0x006f3b7c) = 0xffu;
            }
        }
    }

    r->ecx = ecx;
    r->eflags = gp4::flags::merge(r->eflags, f);
}
GP4_IMPL(0x00517d80, FUN_00517d80, "regs(ecx:u32) -> (ecx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=ptr_00679d30+keys_008245a0+clock_0066d814+gfx_0051d1df; gfields={0x0088ff45:u8{=0,0xff,1}, 0x0088ff44:u8, 0x007ad88e:u8{=0,0x80,0xff}, 0x0088ff46:u8{=0,0xff}, 0x0088ff40:u32{0,1,100,5000,0x8000,0xffff0000}}")
