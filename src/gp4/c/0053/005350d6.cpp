#include <gp4/gp4.h>

// Copies the byte flag [0x007aafd3] to [0x007aafd4] through al (`mov al, [0x7aafd3]; mov [0x7aafd4], al`);
// the rest of eax and the flags are untouched.
// FUNCTION: GP4 0x005350d6
void __cdecl FUN_005350d6(gp4::Regs* r) {
    const uint8_t flag = GP4_GLOBAL(uint8_t, 0x007aafd3);
    GP4_GLOBAL(uint8_t, 0x007aafd4) = flag;
    r->eax = (r->eax & 0xffffff00u) | flag;
}
GP4_IMPL(0x005350d6, FUN_005350d6, "regs(eax:u32) -> (eax); globals=fuzz:i32")
