#include <gp4/gp4.h>
#include <gp4/x87.h>
#include <gp4/flags.h>

// `test ah, 0x41 ; jp`: the C0/C3 bits of an x87 compare status have even parity (both clear or both set).
static inline bool parityEven(uint16_t status) {
    const uint32_t bits = status & 0x4100u;
    return bits == 0u || bits == 0x4100u;
}

// Range test on a float difference: eax = 1 when a - b (kept at extended precision on the x87 stack)
// lies inside the closed interval [0x005f0fec, 0x005f0fe8]; 0 otherwise (an unordered compare gives 0).
// The x87 stack is balanced and ecx and the other registers are untouched. The flags are those of the
// final `xor eax, eax` (return 0) or of the `inc eax` after it (return 1: CF kept clear, ZF/PF cleared).
// FUNCTION: GP4 0x0055b868
void __cdecl FUN_0055b868(gp4::Regs* r, float arg0, float arg1) {
    using namespace gp4::x87;
    const Ext difference = ext_f32(arg0) - ext_f32(arg1);
    bool inRange = true;
    if (parityEven(fcom(ext_f32(GP4_GLOBAL(float, 0x005f0fecu)), difference))) {
        inRange = false;
    } else if (parityEven(fcom(difference, ext_f32(GP4_GLOBAL(float, 0x005f0fe8u))))) {
        inRange = false;
    }
    const uint32_t zeroed = gp4::flags::logic32(0u);                       // xor eax, eax
    if (inRange) {
        r->eax = 1u;
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::inc32(0u, zeroed));   // inc eax
    } else {
        r->eax = 0u;
        r->eflags = gp4::flags::merge(r->eflags, zeroed);
    }
}
GP4_IMPL(0x0055b868, FUN_0055b868, "regs(arg0:f32, arg1:f32) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32")
