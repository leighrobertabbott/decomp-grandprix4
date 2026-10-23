#include <gp4/gp4.h>
#include <gp4/flags.h>

// Packs the 22 selected entries of the byte table 0x007c2a48 (selected where the flag byte of the same
// index in 0x007c2a74 is non-zero) into the list at 0x0066d8f4. When the predicate 0x00520023 leaves
// CF set (>= 2 negative bytes) the entries with the top bit set go first, their count (at least 2) is
// stored at [0x0066fd6c], then the remaining entries follow and the total (at least 2) is stored at
// [0x0066d8ec]; otherwise all selected entries go in table order and the count (at least 2) is stored
// at both. Exit: eax = the last count, ebx = the end of the list, ecx = 0, the flags are those of
// `cmp [0x0066d8ec], 0x16`; edi is saved and restored.
// FUNCTION: GP4 0x00520054
void __cdecl FUN_00520054(gp4::Regs* r) {
    gp4::Regs c = *r;
    gp4::call_regs(0x00520023, c);

    uint8_t* const first = GP4_ARRAY(uint8_t, 0x0066d8f4);
    uint8_t* out = first;
    const uint8_t* const values = GP4_ARRAY(const uint8_t, 0x007c2a48);
    const uint8_t* const used = GP4_ARRAY(const uint8_t, 0x007c2a74);
    int32_t count;

    if ((c.eflags & 1u) == 0u) {
        for (int i = 0; i < 0x16; ++i) {
            if (used[i] != 0u) {
                *out++ = values[i];
            }
        }
        count = static_cast<int32_t>(out - first);
        if (count < 2) count = 2;
        GP4_GLOBAL(int32_t, 0x0066fd6c) = count;
        GP4_GLOBAL(int32_t, 0x0066d8ec) = count;
    } else {
        for (int i = 0; i < 0x16; ++i) {
            if (used[i] != 0u && static_cast<int8_t>(values[i]) < 0) {
                *out++ = values[i];
            }
        }
        count = static_cast<int32_t>(out - first);
        if (count < 2) count = 2;
        GP4_GLOBAL(int32_t, 0x0066fd6c) = count;
        for (int i = 0; i < 0x16; ++i) {
            if (used[i] != 0u && static_cast<int8_t>(values[i]) >= 0) {
                *out++ = values[i];
            }
        }
        count = static_cast<int32_t>(out - first);
        if (count < 2) count = 2;
        GP4_GLOBAL(int32_t, 0x0066d8ec) = count;
    }

    r->eax = static_cast<uint32_t>(count);
    r->ebx = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(out));
    r->ecx = 0u;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(static_cast<uint32_t>(count), 0x16u));
}
GP4_IMPL(0x00520054, FUN_00520054, "regs() -> (eax, ebx, ecx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007ad8b2:u8{=0xff,0xff,0}, 0x007c2a48*22/1:u8, 0x007c2a74*22/1:u8{=0,0,0,0,0,0,0,0,0,0,0,1}}")
