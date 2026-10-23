#include <gp4/gp4.h>
#include <gp4/flags.h>

// Kept out of line: MSVC otherwise merges the two calls into one call with a selected address, hiding
// the callees from the shape audit.
static __declspec(noinline) void present_0051d1a8(gp4::Regs& c) { gp4::call_regs(0x0051d1a8, c); }
static __declspec(noinline) void present_00510037(gp4::Regs& c) { gp4::call_regs(0x00510037, c); }

// Frame pacing and presentation. Unless [0x007aafd4] is set, the timer fraction 0x0054e6af is stored in
// [0x006f2c00] and then polled until it reaches the step period [0x007ad8b8] (unsigned), or at once when
// the byte [0x007ab020] is 2 and [0x007a8df8] is not 0xff; 0x0054e615 then restarts the timer. The frame is
// presented through 0x00510037 when [0x007ad869] is set, else 0x0051d1a8. Finally
// [0x0088f6dc] = ((max([0x006f2c00], [0x007ad8b8]) (signed) << 2) * 0x40) / 0x10000: eax holds the quotient,
// edx the remainder, ebp 0x10000, and idiv leaves the flags of the preceding `mul edx`.
// FUNCTION: GP4 0x00521229
void __cdecl Frame_PaceAndPresent(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint8_t, 0x006f3b79) = 0u;
    if (GP4_GLOBAL(uint8_t, 0x007aafd4) == 0u) {
        gp4::call_regs(0x0054e6af, c);
        GP4_GLOBAL(uint32_t, 0x006f2c00) = c.eax;
        for (;;) {
            gp4::call_regs(0x0054e6af, c);
            if (GP4_GLOBAL(uint8_t, 0x007ab020) == 2u && GP4_GLOBAL(uint8_t, 0x007a8df8) != 0xffu) {
                break;
            }
            if (c.eax >= GP4_GLOBAL(uint32_t, 0x007ad8b8)) {
                break;
            }
        }
        gp4::call_regs(0x0054e615, c);
    }
    if (GP4_GLOBAL(uint8_t, 0x007ad869) == 0u) {
        present_0051d1a8(c);
    } else {
        present_00510037(c);
    }

    uint32_t value = GP4_GLOBAL(uint32_t, 0x006f2c00);
    const uint32_t period = GP4_GLOBAL(uint32_t, 0x007ad8b8);
    if (static_cast<int32_t>(value) < static_cast<int32_t>(period)) {
        value = period;
    }
    value <<= 2;
    const uint64_t product = static_cast<uint64_t>(value) * 0x40u;
    const uint32_t low = static_cast<uint32_t>(product);
    const uint32_t high = static_cast<uint32_t>(product >> 32);
    int32_t remainder;
    const int32_t quotient = gp4::idiv64(static_cast<int64_t>(product), 0x10000, &remainder);
    GP4_GLOBAL(int32_t, 0x0088f6dc) = quotient;

    // mul sets CF = OF = (high != 0) and ZF/SF/PF from the low half; idiv leaves them.
    uint32_t flags = gp4::flags::logic32(low);
    if (high != 0u) {
        flags |= gp4::flags::CF | gp4::flags::OF;
    }
    r->eax = static_cast<uint32_t>(quotient);
    r->edx = static_cast<uint32_t>(remainder);
    r->ebp = 0x10000u;
    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x00521229, Frame_PaceAndPresent, "regs() -> (eax, edx, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007aafd4:u8{=0,1}, 0x007ab020:u8{=0,1,2}, 0x007a8df8:u8{=0xff,0,1}, 0x007ad869:u8{=0,1}, 0x007ad8b8:i32{=0,1,2,0x10,0x100,0x4000}}; emu=skip:win32 PeekMessageA")
