#include <gp4/gp4.h>
#include <gp4/flags.h>

// Right-aligned variant of 0x0054654a: copies the bytes of a text string (everything >= 0x14, up
// to the first control byte or NUL, which is not copied) into the surface buffer ending at
// base pointer 0x831568 + x + y * row pitch 0xb1bf40, i.e. starting `length` bytes earlier. The
// length comes from the string scanner 0x546249 (esi = text, length returned in eax). eax, esi and
// edi are saved and restored; the flags left behind are those of the final `cmp al, 0x14` on the
// terminating byte.
// FUNCTION: GP4 0x005465bb
void __cdecl FUN_005465bb(gp4::Regs* r, int32_t arg0, int32_t arg1, const uint8_t* arg2) {
    gp4::Regs scan = {};
    scan.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(arg2));
    gp4::call_regs(0x00546249, scan);

    uint32_t address = static_cast<uint32_t>(arg1) * GP4_GLOBAL(uint32_t, 0x00b1bf40);
    address += static_cast<uint32_t>(arg0);
    address += GP4_GLOBAL(uint32_t, 0x00831568);
    address -= scan.eax;

    uint8_t* dst = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address));
    const uint8_t* text = arg2;
    while (*text >= 0x14u) {
        *dst++ = *text++;
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(*text, 0x14u));
}
GP4_IMPL(0x005465bb, FUN_005465bb, "regs(eax:u32, esi:u32, edi:u32, arg0:i32[0..64], arg1:i32[0..8], arg2:ptr[0x200]:bytes) -> (cf, pf, af, zf, sf, of); pop=12; globals=fuzz:i32+layout=surf_0054654a")
