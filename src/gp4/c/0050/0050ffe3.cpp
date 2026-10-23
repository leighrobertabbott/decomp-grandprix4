#include <gp4/gp4.h>
#include <gp4/flags.h>

// Hand-written helper of the renderer's record walker (called from 0x0050fa26, followed by stc; popal):
// stores in 0x0073d1c8 the index of the record at 0x0073d1c4 within the 0x160-byte record array that starts
// at the pointer 0x00891500, plus the low 11 bits of the word at +0x1a of that first record. Leaves
// eax = the stored value, edx = the 11-bit field, ebp = 0x160 and the flags of the final add.
// FUNCTION: GP4 0x0050ffe3
void __cdecl FUN_0050ffe3(gp4::Regs* r) {
    uint8_t* first = GP4_GLOBAL(uint8_t*, 0x00891500);
    const int32_t index = (int32_t)(GP4_GLOBAL(uint32_t, 0x0073d1c4) - (uint32_t)(uintptr_t)first) / 0x160;
    const uint32_t bank = GP4_FIELD(uint16_t, first, 0x1a) & 0x7ffu;
    const uint32_t sum = (uint32_t)index + bank;
    GP4_GLOBAL(uint32_t, 0x0073d1c8) = sum;
    r->eax = sum;
    r->edx = bank;
    r->ebp = 0x160;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::add32((uint32_t)index, bank));
}
GP4_IMPL(0x0050ffe3, FUN_0050ffe3, "regs() -> (eax, edx, ebp, cf, pf, af, zf, sf, of); gfields={0x00891500:ptr[0x40]:{0x1a:u16}, 0x0073d1c4:u32}")
