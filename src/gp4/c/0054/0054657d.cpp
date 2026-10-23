#include <gp4/gp4.h>
#include <gp4/flags.h>

// Copies the bytes >= 0x14 of a text string (up to the first control byte or NUL, which is not
// copied) into the text/frame buffer, centred: destination = base pointer 0x831568 + x + y * row
// pitch 0xb1bf40 - (length / 2), the length coming from 0x00546249 (esi = the text). eax, esi and
// edi are pushed and popped, so every register comes back unchanged (eax is the caller's value,
// which the wrapper 0x005461b9 hands straight back); the flags are those of the final
// `cmp al, 0x14` against the terminating byte.
// FUNCTION: GP4 0x0054657d
void __cdecl FUN_0054657d(gp4::Regs* r, int32_t arg0, int32_t arg1, const uint8_t* arg2) {
    gp4::Regs measure = {};
    measure.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(arg2));
    gp4::call_regs(0x00546249, measure);
    const uint32_t half = measure.eax >> 1;

    uint32_t address = static_cast<uint32_t>(arg1) * GP4_GLOBAL(uint32_t, 0x00b1bf40);
    address += static_cast<uint32_t>(arg0);
    address += GP4_GLOBAL(uint32_t, 0x00831568);
    address -= half;

    uint8_t* dst = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address));
    const uint8_t* src = arg2;
    uint32_t al = *src;
    while (al >= 0x14u) {
        *dst++ = static_cast<uint8_t>(al);
        ++src;
        al = *src;
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(al, 0x14u));
}
GP4_IMPL(0x0054657d, FUN_0054657d, "regs(eax:u32, arg0:i32[0..64], arg1:i32[0..8], arg2:ptr[0x200]:bytes) -> (eax, cf, pf, af, zf, sf, of); pop=12; globals=fuzz:i32+layout=surf_0054654a")
