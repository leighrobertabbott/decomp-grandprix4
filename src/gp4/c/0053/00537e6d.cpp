#include <gp4/gp4.h>
#include <gp4/flags.h>

// When the level [0x0081e5c4] is above 0x20 (unsigned): sets bit 0x8000 in the flag dword at
// 0x00829a28 (record 0x00829a20, +8) and stores 0x3b5380 into [0x008299f8]; edx is left pointing at
// 0x008299f8. Otherwise nothing happens. The flags are those of `cmp [0x81e5c4], 0x20`, or of the
// `or` on the taken path.
// FUNCTION: GP4 0x00537e6d
void __cdecl FUN_00537e6d(gp4::Regs* r) {
    const uint32_t level = GP4_GLOBAL(uint32_t, 0x0081e5c4);
    uint32_t arith = gp4::flags::sub32(level, 0x20u);
    if (level > 0x20u) {
        uint8_t* const record = &GP4_GLOBAL(uint8_t, 0x00829a20);
        const uint32_t flags = GP4_FIELD(uint32_t, record, 8) | 0x8000u;
        GP4_FIELD(uint32_t, record, 8) = flags;
        arith = gp4::flags::logic32(flags);
        GP4_GLOBAL(uint32_t, 0x008299f8) = 0x003b5380u;
        r->edx = 0x008299f8u;
    }
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x00537e6d, FUN_00537e6d, "regs(edx:u32) -> (edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0081e5c4:u32{0,0x20,0x21,0x100,0xffffffff}}")
