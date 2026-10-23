#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sound trigger for sample 0x16 (looping effect): runs only when the byte [0x007c2ea9] has its sign bit
// set and esi equals the current record [0x00679d2c]. Sound off ([0x007ad868] zero): the stub 0x0050a050
// (0x16, 0) is called inside pushal/popal. Sound on and unmuted ([0x00852d6a] zero): [0x0088f6cc] = 0x16,
// the sample test 0x0051f27f (eax = 0x16, CF = table entry in use) runs and, when CF is set, the channel
// request cells are filled ([0x0088fbac] = 0, [0x0088f6e0] = 0xff, [0x0088f6d0] = [0x0088f6f0] * 2,
// [0x0088f6d4] = 0x100000, [0x0088f6d8] = 0xa000 - the compare of [0x007ab185] with 0xff selects 0xa000
// either way) and 0x0051f263 starts the channel. pushal/popal restore every register; the flags are
// those of the last flag writer on the path taken. The test of [eax + 0x88fb28] after
// `mov al, 0xff; cmp al, 0; jne` never runs (always jumps) and neither does the `jne` after
// `cmp al, 0xff`.
// FUNCTION: GP4 0x0051ab9a
void __cdecl FUN_0051ab9a(gp4::Regs* r) {
    const uint8_t armed = GP4_GLOBAL(uint8_t, 0x007c2ea9);
    if (static_cast<int8_t>(armed) >= 0) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(armed));
        return;
    }

    const uint32_t current = GP4_GLOBAL(uint32_t, 0x00679d2c);
    if (r->esi != current) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(r->esi, current));
        return;
    }

    const uint8_t enabled = GP4_GLOBAL(uint8_t, 0x007ad868);
    if (enabled == 0u) {
        gp4::stdcall_<0x0050a050, uint32_t>(0x16u, 0u);
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(enabled, 0u));
        return;
    }

    const uint8_t muted = GP4_GLOBAL(uint8_t, 0x00852d6a);
    if (muted != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(muted));
        return;
    }

    GP4_GLOBAL(uint32_t, 0x0088f6cc) = 0x16u;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eax = 0x16u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(0xffu, 0u));
    gp4::call_regs(0x0051f27f, c);
    if ((c.eflags & gp4::CF) == 0u) {
        r->eflags = gp4::flags::merge(r->eflags, c.eflags);
        return;
    }

    GP4_GLOBAL(uint32_t, 0x0088fbac) = 0u;
    GP4_GLOBAL(uint8_t, 0x0088f6e0) = 0xffu;
    GP4_GLOBAL(uint32_t, 0x0088f6d0) = GP4_GLOBAL(uint32_t, 0x0088f6f0) << 1;
    GP4_GLOBAL(uint32_t, 0x0088f6d4) = 0x100000u;
    GP4_GLOBAL(uint32_t, 0x0088f6d8) = 0xa000u;
    c.eax = 0xa000u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007ab185), 0xffu));
    gp4::call_regs(0x0051f263, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0051ab9a, FUN_0051ab9a, "regs(esi:u32{=0,1,2,3}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=full_00518b09+chan_005188f5+chan_00518654+snd_00518758+sndsel_00518545; gfields={0x007c2ea9:u8{0x80,0xff,0x81,0x80,0,0x7f}, 0x00679d2c:u32{=0,1,2,3}, 0x007ad868:u8{0,1,1}, 0x00852d6a:u8{0,0,1}, 0x007ab185:u8{0xff,0,1}, 0x00b1cb50:u32{0,1,0x8000}}")
