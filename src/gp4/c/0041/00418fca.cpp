#include <gp4/gp4.h>

// FUNCTION: GP4 0x00418fca
void __cdecl FUN_00418fca(gp4::Regs* r) {
    r->eax = GP4_GLOBAL(uint32_t, 0x00603a64);
}
GP4_IMPL(0x00418fca, FUN_00418fca, "regs() -> (eax); globals=fuzz:i32")
