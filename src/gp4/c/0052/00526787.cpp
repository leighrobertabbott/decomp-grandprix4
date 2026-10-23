#include <gp4/gp4.h>
#include <gp4/flags.h>

// Low 32 bits of (a * b) >> shift on the signed 64-bit product (imul; shrd eax, edx, shift).
static inline int32_t scaled(int32_t a, int32_t b, int shift) {
    return static_cast<int32_t>(static_cast<uint32_t>((static_cast<int64_t>(a) * b) >> shift));
}

// pushal wrapper that eases the camera zoom [0x00954170] towards its target and republishes the selected car.
// A zoom of 0x14 is first reset to 0x100. In the replay mode [0x00679bdc] != 0 the zoom is 0x100 (0x14 for
// mode 0xb) and [0x00865fc0] = 0x100. In mode 0 the target is 0x100, or the value [0x007ad818] when the byte
// [0x0095416a] is 2, [0x007ad81d] is 0xff and both car tests 0x004081fc / 0x004081e6 leave CF clear; the zoom
// then moves towards it by the clamped step (difference * [0x006f2e90] >> 12 * [0x00954174] >> 14, at least
// [0x00954178] and at most the distance), stored in [0x00954170] and [0x00865fc0]. 0x00526393 then rebuilds the
// view scale from the zoom; the selected car [0x00679d30] gives [0x00679b78] = car +0x1c and is stored in
// [0x00679d2c] (mode 0) or [0x00679be4], and 0x00526465, 0x0052659d (ebx = 0x00679c28 + 0x14 * mode) and
// 0x0051e5b2 refresh the HUD state. popal restores every register; the flags are the last callee's.
// FUNCTION: GP4 0x00526787
void __cdecl FUN_00526787(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.esi = GP4_GLOBAL(uint32_t, 0x00679d30);
    c.eax = GP4_GLOBAL(uint32_t, 0x00954170);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0x14u));
    if (c.eax == 0x14u) {
        c.eax = 0x100u;
        GP4_GLOBAL(uint32_t, 0x00954170) = c.eax;
    }
    c.eax = 0x100u;
    const uint32_t mode = GP4_GLOBAL(uint32_t, 0x00679bdc);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(mode, 0u));
    if (mode != 0u) {
        GP4_GLOBAL(uint32_t, 0x00954170) = c.eax;
        GP4_GLOBAL(uint32_t, 0x00865fc0) = c.eax;
        const uint32_t again = GP4_GLOBAL(uint32_t, 0x00679bdc);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(again, 0xbu));
        if (again == 0xbu) {
            c.eax = 0x14u;
            GP4_GLOBAL(uint32_t, 0x00954170) = c.eax;
        }
    } else {
        const uint8_t view = GP4_GLOBAL(uint8_t, 0x0095416a);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(view, 2u));
        if (view == 2u) {
            const uint8_t gate = GP4_GLOBAL(uint8_t, 0x007ad81d);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(gate, 0xffu));
            if (gate == 0xffu) {
                gp4::call_regs(0x004081fc, c);
                if ((c.eflags & gp4::CF) == 0u) {
                    gp4::call_regs(0x004081e6, c);
                    if ((c.eflags & gp4::CF) == 0u) {
                        c.eax = GP4_GLOBAL(uint32_t, 0x007ad818);
                    }
                }
            }
        }
        const uint32_t zoom = GP4_GLOBAL(uint32_t, 0x00954170);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, zoom));
        if (c.eax != zoom) {
            const int32_t difference = static_cast<int32_t>(c.eax - GP4_GLOBAL(uint32_t, 0x00954170));
            uint32_t distance = static_cast<uint32_t>(difference);
            if (difference < 0) {
                distance = 0u - distance;
            }
            int32_t step = scaled(difference, GP4_GLOBAL(int32_t, 0x006f2e90), 12);
            step = scaled(step, GP4_GLOBAL(int32_t, 0x00954174), 14);
            const int32_t least = GP4_GLOBAL(int32_t, 0x00954178);
            if (step < 0) {
                int32_t magnitude = static_cast<int32_t>(0u - static_cast<uint32_t>(step));
                if (magnitude < least) {
                    magnitude = GP4_GLOBAL(int32_t, 0x00954178);
                }
                step = static_cast<int32_t>(0u - static_cast<uint32_t>(magnitude));
            } else if (step < least) {
                step = GP4_GLOBAL(int32_t, 0x00954178);
            }
            uint32_t moved;
            if (step < 0) {
                uint32_t magnitude = 0u - static_cast<uint32_t>(step);
                if (magnitude >= distance) {
                    magnitude = distance;
                }
                moved = 0u - magnitude;
            } else {
                moved = static_cast<uint32_t>(step);
                if (moved >= distance) {
                    moved = distance;
                }
            }
            c.eax = moved + GP4_GLOBAL(uint32_t, 0x00954170);
            GP4_GLOBAL(uint32_t, 0x00954170) = c.eax;
            GP4_GLOBAL(uint32_t, 0x00865fc0) = c.eax;
        }
    }

    c.eax = GP4_GLOBAL(uint32_t, 0x00954170);
    gp4::call_regs(0x00526393, c);
    c.eax = GP4_FIELD(uint32_t, GP4_GLOBAL(uint32_t, 0x00679d30), 0x1c);
    GP4_GLOBAL(uint32_t, 0x00679b78) = c.eax;
    c.edx = GP4_GLOBAL(uint32_t, 0x00679d30);
    c.eax = GP4_GLOBAL(uint32_t, 0x00679bdc);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
    if (c.eax == 0u) {
        GP4_GLOBAL(uint32_t, 0x00679d2c) = c.edx;
    } else {
        GP4_GLOBAL(uint32_t, 0x00679be4) = c.edx;
    }
    c.ebx = 0x14u;
    const uint64_t product = static_cast<uint64_t>(c.eax) * c.ebx;
    c.eax = static_cast<uint32_t>(product);
    c.edx = static_cast<uint32_t>(product >> 32);
    c.ebx = c.eax + 0x00679c28u;
    gp4::call_regs(0x00526465, c);
    gp4::call_regs(0x0052659d, c);
    gp4::call_regs(0x0051e5b2, c);

    // popal: every register comes back, the flags stay.
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00526787, FUN_00526787, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00679d30:ptr[0x420]:{*bytes, 0x1c:ptr[464]:bytes, 0x114:u32{=0,0,0,0,1,0x8943a0,0x80000000,0xffffffff}, 0x202:u8[0..21], 0xe4:u8{=0,3,4,3,4,1}, 0x25f:u8{=0,8,0x10}}, 0x00679bdc:u32{=0,0,1,0xb}, 0x0095416a:u8{=0,1,2,2}, 0x007ad81d:u8{=0xff,0xff,0}, 0x00954170:u32{=0x14,0x100,0x80,0x200,0x1f00}, 0x007ad818:u32{=0x100,0x180,0x14,0x1000,0x80}, 0x006f2e90:i32{=0x1000,0x4000,-0x1000,0x100}, 0x00954174:i32{=0x400,0x4000,-0x400}, 0x00954178:i32{=1,0x10,0x40}, 0x00874fb4:u32{=0,1}, 0x006020b0*22/0x60:f64[-1000000..1000000], 0x006020b8*22/0x60:f64[-1000000..1000000], 0x006020c0*22/0x60:f64[-1000000..1000000], 0x006020c8*22/0x60:f64[-1000000..1000000], 0x006020d8*22/0x60:f64[-1000000..1000000], 0x00875200:u32, 0x00875204:u32}")
