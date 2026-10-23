#include <gp4/gp4.h>
#include <gp4/flags.h>

// Saves the state blocks: for each 8-byte entry (pointer, length) of the table at 0x00830ac8 (a zero
// length ends it) the length bytes at the pointer are copied one after the other into the buffer
// starting at 0x00830895 (the blocks 0x00541dfe copies back), then the byte [0x00830894] is set to 0xff.
// eax, ebx, ecx, esi and edi are pushed and popped, so only the flags change: they are those of the
// last `cmp dword [ebx + 4], 0` (zero against zero).
// FUNCTION: GP4 0x00541dd0
void __cdecl FUN_00541dd0(gp4::Regs* r) {
    const int32_t step = ((r->eflags & 0x400u) != 0u) ? -1 : 1;
    uint8_t* dest = &GP4_GLOBAL(uint8_t, 0x00830895);
    const uint32_t* entry = reinterpret_cast<const uint32_t*>(&GP4_GLOBAL(uint8_t, 0x00830ac8));
    while (entry[1] != 0u) {
        const uint8_t* source = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(entry[0]));
        for (uint32_t count = entry[1]; count != 0u; --count) {
            *dest = *source;
            dest += step;
            source += step;
        }
        entry += 2;
    }
    GP4_GLOBAL(uint8_t, 0x00830894) = 0xffu;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(0u, 0u));
}
GP4_IMPL(0x00541dd0, FUN_00541dd0, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x00830894:u8{=0,1,0xff}, 0x00830895*563/1:u8}")
