#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sets bit 7 of the byte 0x007c2ea2, clears the byte 0x007c2ea5 and the word 0x007c2e70 and returns CF = 0
// (clc). The other flags are those of the `or byte ptr [0x7c2ea2], 0x80` (result has bit 7 set).
// FUNCTION: GP4 0x00511d5c
void __cdecl FUN_00511d5c(gp4::Regs* r) {
    const uint8_t value = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x007c2ea2) | 0x80u);
    GP4_GLOBAL(uint8_t, 0x007c2ea2) = value;
    GP4_GLOBAL(uint8_t, 0x007c2ea5) = 0u;
    GP4_GLOBAL(uint16_t, 0x007c2e70) = 0u;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(value) & ~static_cast<uint32_t>(gp4::flags::CF));
}
GP4_IMPL(0x00511d5c, FUN_00511d5c, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32")
