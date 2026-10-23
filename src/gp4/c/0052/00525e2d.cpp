#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal wrapper that rebuilds the view bounds. [0x00875248] = [0x00875250]; unless [0x00874f44] == 1 the
// word table that ends at 0x0073a2ae is cleared: [0x008751a8] + 1 words (rep stosw, the direction flag
// selects the stepping) are filled with the low word of [0x008751a4]. [0x00874ee4] = [0x0087525c] *
// [0x00875254] + [0x00875258] + [0x00874ef0]. Then 0x005500b0 (edge bounds), 0x00526393 with the value
// [0x00875278] (clamp and scale) and, when the byte [0x007ad869] is set, 0x00510c70. [0x0095422e] =
// [0x008751dc]; when the byte [0x0095416a] is set and [0x00954224] is not -1 the latter replaces
// [0x00875248]. popal restores every register; the flags are those of the final `cmp byte`
// (or `cmp eax, -1`).
// FUNCTION: GP4 0x00525e2d
void __cdecl FUN_00525e2d(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint32_t, 0x00875248) = GP4_GLOBAL(uint32_t, 0x00875250);

    if (GP4_GLOBAL(uint32_t, 0x00874f44) != 1u) {
        uint32_t count = GP4_GLOBAL(uint32_t, 0x008751a8) + 1u;
        uint32_t dst = 0x0073a2aeu - count * 2u;
        const uint16_t word = static_cast<uint16_t>(GP4_GLOBAL(uint32_t, 0x008751a4));
        const uint32_t step = ((r->eflags & 0x400u) != 0u) ? 0xfffffffeu : 2u;
        while (count != 0u) {
            GP4_FIELD(uint16_t, dst, 0) = word;
            dst += step;
            --count;
        }
    }

    const int32_t product = static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x0087525c)) *
                            static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x00875254));
    GP4_GLOBAL(uint32_t, 0x00874ee4) =
        static_cast<uint32_t>(product) + GP4_GLOBAL(uint32_t, 0x00875258) + GP4_GLOBAL(uint32_t, 0x00874ef0);

    gp4::call_regs(0x005500b0, c);
    c.eax = GP4_GLOBAL(uint32_t, 0x00875278);
    gp4::call_regs(0x00526393, c);
    const uint8_t soundFlag = GP4_GLOBAL(uint8_t, 0x007ad869);
    if (soundFlag != 0u) {
        gp4::call_regs(0x00510c70, c);
    }
    GP4_GLOBAL(uint32_t, 0x0095422e) = GP4_GLOBAL(uint32_t, 0x008751dc);

    const uint8_t override_flag = GP4_GLOBAL(uint8_t, 0x0095416a);
    uint32_t flags = gp4::flags::sub8(override_flag, 0u);
    if (override_flag != 0u) {
        const uint32_t value = GP4_GLOBAL(uint32_t, 0x00954224);
        flags = gp4::flags::sub32(value, 0xffffffffu);
        if (value != 0xffffffffu) {
            GP4_GLOBAL(uint32_t, 0x00875248) = value;
        }
    }
    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x00525e2d, FUN_00525e2d, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x008751a8:i32{=-1,0,1,3,8}, 0x00874f44:u32{=0,1,1,2}, 0x007ad869:u8{=0,1}, 0x0095416a:u8{=0,1}, 0x00954224:i32{=-1,0,5,0x20}, 0x007ad844:u8{=0,0xff}}")
