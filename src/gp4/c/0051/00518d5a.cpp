#include <gp4/gp4.h>
#include <gp4/flags.h>

// Starts the channel-0x20 sound request: scales [0x0088fc20] * [0x0088f6f0] (signed 64-bit product)
// down by 2^14 (shrd by 14, low dword). When [0x00852d6a] is zero, [0x0088f6cc] = 0x20 and the
// channel test 0x0051f27f (eax = 0x20, CF = table entry in use) runs; if CF is set, [0x0088fbac] = 0,
// [0x0088f6e0] = 0xff, [0x0088f6d0] = scaled * 2, [0x0088f6d4] = 0x100000, [0x0088f6d8] = 0xa000
// (the compare of [0x007ab185] with 0xff selects 0xa000 either way) and the channel setup 0x0051f263
// runs. Then, if [0x007ad868] is zero, the stub 0x0050a050(0x20, 0) is called inside pushal/popal, and
// [0x00b1d3e0] = 1. eax, edx and every other register are restored; the flags are those of
// `cmp byte [0x007ad868], 0`. Two branches of the original are dead: `mov al, 0xff; cmp al, 0; jne`
// always jumps (so the test of [eax + 0x88fb28] never runs) and `cmp al, 0xff; jne` after
// `mov al, 0xff` never jumps.
// FUNCTION: GP4 0x00518d5a
void __cdecl FUN_00518d5a(gp4::Regs* r) {
    const int64_t product = static_cast<int64_t>(GP4_GLOBAL(int32_t, 0x0088fc20)) *
                            static_cast<int64_t>(GP4_GLOBAL(int32_t, 0x0088f6f0));
    const uint32_t low = static_cast<uint32_t>(product);
    const uint32_t high = static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32);
    const uint32_t scaled = (low >> 14) | (high << 18);

    if (GP4_GLOBAL(uint8_t, 0x00852d6a) == 0u) {
        GP4_GLOBAL(uint32_t, 0x0088f6cc) = 0x20u;

        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.st_xin_mask = 0;
        c.st_xout_mask = 0;
        c.eax = 0x20u;
        c.edx = scaled;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(0xffu, 0u));
        gp4::call_regs(0x0051f27f, c);
        if ((c.eflags & gp4::CF) != 0u) {
            GP4_GLOBAL(uint32_t, 0x0088fbac) = 0u;
            GP4_GLOBAL(uint8_t, 0x0088f6e0) = 0xffu;
            GP4_GLOBAL(uint32_t, 0x0088f6d0) = scaled << 1;
            GP4_GLOBAL(uint32_t, 0x0088f6d4) = 0x100000u;
            GP4_GLOBAL(uint32_t, 0x0088f6d8) = 0xa000u;
            c.eax = 0xa000u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007ab185), 0xffu));
            gp4::call_regs(0x0051f263, c);
        }
    }

    const uint8_t quiet = GP4_GLOBAL(uint8_t, 0x007ad868);
    if (quiet == 0u) {
        gp4::stdcall_<0x0050a050, uint32_t>(0x20u, 0u);
    }
    GP4_GLOBAL(uint8_t, 0x00b1d3e0) = 1u;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(quiet, 0u));
}
GP4_IMPL(0x00518d5a, FUN_00518d5a, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=full_00518b09+chan_005188f5+chan_00518654+snd_00518758+sndsel_00518545; gfields={0x00852d6a:u8{0,0,1}, 0x007ad868:u8{0,1}, 0x007ab185:u8{0xff,0,1}, 0x00b1cc68:u32{0,1,0x12345678}}")
