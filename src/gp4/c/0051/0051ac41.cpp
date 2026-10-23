#include <gp4/gp4.h>
#include <gp4/flags.h>

// Byte [0x0088fb28 + index]: the per-sample status bytes (bit 7 = sample usable).
static __declspec(noinline) uint8_t SampleStatus(uint32_t index) {
    return GP4_ARRAY(uint8_t, 0x0088fb28)[index];
}

// Sound trigger for sample 0x16 that additionally needs the status bit: runs only when the byte
// [0x007c2ea9] has its sign bit set and esi equals the current record [0x00679d2c]. Sound off
// ([0x007ad868] zero): the stub 0x0050a060(0x16) is called inside pushal/popal. Sound on and unmuted
// ([0x00852d6a] zero): [0x0088f6cc] = 0x16; when bit 7 of the status byte of sample 0x16 is set the
// sample test 0x0051f27f (eax = 0x16, CF = table entry in use) runs and, when CF is set,
// [0x0088fbac] = 0, [0x0088f6e0] = 0 and 0x0051f263 starts the channel with eax = 0. (The request
// cell fill after `cmp al, 0xff` is never reached: al is 0.) pushal/popal restore every register; the
// flags are those of the last flag writer on the path taken.
// FUNCTION: GP4 0x0051ac41
void __cdecl FUN_0051ac41(gp4::Regs* r) {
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
        gp4::stdcall_<0x0050a060, void>(0x16u);
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(enabled, 0u));
        return;
    }

    const uint8_t muted = GP4_GLOBAL(uint8_t, 0x00852d6a);
    if (muted != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(muted));
        return;
    }

    GP4_GLOBAL(uint32_t, 0x0088f6cc) = 0x16u;

    const uint32_t status = SampleStatus(0x16u) & 0x80u;
    if (status == 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(status));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eax = 0x16u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(status));
    gp4::call_regs(0x0051f27f, c);
    if ((c.eflags & gp4::CF) == 0u) {
        r->eflags = gp4::flags::merge(r->eflags, c.eflags);
        return;
    }

    GP4_GLOBAL(uint32_t, 0x0088fbac) = 0u;
    GP4_GLOBAL(uint8_t, 0x0088f6e0) = 0u;
    c.eax = 0u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(0u, 0xffu));
    gp4::call_regs(0x0051f263, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0051ac41, FUN_0051ac41, "regs(esi:u32{=0,1,2,3}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=full_00518b09+chan_005188f5+chan_00518654+snd_00518758+sndsel_00518545; gfields={0x007c2ea9:u8{0x80,0xff,0x81,0x80,0,0x7f}, 0x00679d2c:u32{=0,1,2,3}, 0x007ad868:u8{0,1,1}, 0x00852d6a:u8{0,0,1}, 0x0088fb3e:u8{0,0x80,0xff,0x7f}, 0x00b1cb50:u32{0,1,0x8000}}")
