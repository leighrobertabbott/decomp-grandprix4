#include <gp4/gp4.h>
#include <gp4/flags.h>

// Constant offset (into the 16-byte record table at 0x8904d4) of the element group `group`.
static __declspec(noinline) uint32_t groupOffset(uint32_t group) {
    return GP4_ARRAY(uint32_t, 0x00890a74)[group];
}

// Sets the image index at +4 of the first record of 2-D overlay element group 0xd to 0x2e (0x60 when
// the byte [0x88ff46] is 0xff), then draws element record 0xa through the gate 0x0051d25e with frame
// 0 when bit 7 of [0x7ad88e] is set, else frame 1. pushal/popal restore every register, so only the
// flags survive: those of the gate.
// FUNCTION: GP4 0x0051784d
void __cdecl FUN_0051784d(gp4::Regs* r) {
    const uint32_t buffer = GP4_GLOBAL(uint32_t, 0x00874ee4);
    const uint32_t group = 0xdu;

    uint32_t* const record = reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(groupOffset(group) + 0x008904d4u));
    record[1] = 0x2eu;
    if (GP4_GLOBAL(uint8_t, 0x0088ff46) == 0xffu) {
        record[1] = 0x60u;
    }

    const uint32_t gate = GP4_GLOBAL(uint8_t, 0x007ad88e) & 0x80u;
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.edi = buffer;
    c.ebx = 0xau;
    c.ebp = group;
    c.eax = (gate != 0u) ? 0u : 1u;
    c.edx = 0u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(gate));
    gp4::call_regs(0x0051d25e, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0051784d, FUN_0051784d, "regs() -> (cf, pf, af, zf, sf, of); globals=layout=gfx_0051d1df; gfields={0x007ad88e:u8{=0,0x80,0xff}, 0x0088ff46:u8{=0,0xff}}")
