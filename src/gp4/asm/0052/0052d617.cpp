#include <gp4/gp4.h>
#include <gp4/flags.h>

// Record setup of a menu item (esi): remembers the item in [0x0081e49c], runs the menu screen loop 0x0053d4f9
// (pushal/popal around it, so only its flags survive), sets bit 7 of the item flag byte +0x1f and reads the
// item's current value with 0x00539944 (ebx = the value cell, esi = the item). That value fills the five
// dwords 0x0081e4c0 / c4 / c8 / d0 / cc; then [0x0081e4dc] = dword +0x12, [0x0081e4e0] = word +0x30, the bytes
// [0x0081e4e4] = +0x32 and [0x0081e4e8] = +0x34, and [0x0081e4e7] = 0. eax ends as word +0x30 with its low byte
// replaced by byte +0x34; the flags are those 0x00539944 leaves.
// FUNCTION: GP4 0x0052d617
void __cdecl FUN_0052d617(gp4::Regs* r) {
    const uint32_t item = r->esi;
    GP4_GLOBAL(uint32_t, 0x0081e49c) = item;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0053d4f9, c);

    const uint32_t marked = GP4_FIELD(uint8_t, item, 0x1f) | 0x80u;
    GP4_FIELD(uint8_t, item, 0x1f) = static_cast<uint8_t>(marked);

    gp4::Regs d = *r;
    d.st_in = 0;
    d.st_out = 0;
    d.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(marked));
    gp4::call_regs(0x00539944, d);

    const uint32_t value = d.eax;
    GP4_GLOBAL(uint32_t, 0x0081e4c0) = value;
    GP4_GLOBAL(uint32_t, 0x0081e4c4) = value;
    GP4_GLOBAL(uint32_t, 0x0081e4c8) = value;
    GP4_GLOBAL(uint32_t, 0x0081e4d0) = value;
    GP4_GLOBAL(uint32_t, 0x0081e4cc) = value;
    GP4_GLOBAL(uint32_t, 0x0081e4dc) = GP4_FIELD(uint32_t, item, 0x12);
    const uint32_t word = GP4_FIELD(uint16_t, item, 0x30);
    GP4_GLOBAL(uint32_t, 0x0081e4e0) = word;
    GP4_GLOBAL(uint8_t, 0x0081e4e4) = GP4_FIELD(uint8_t, item, 0x32);
    const uint8_t last = GP4_FIELD(uint8_t, item, 0x34);
    GP4_GLOBAL(uint8_t, 0x0081e4e8) = last;
    GP4_GLOBAL(uint8_t, 0x0081e4e7) = 0;

    r->eax = (word & 0xffffff00u) | last;
    r->eflags = d.eflags;
}
GP4_IMPL(0x0052d617, FUN_0052d617, "regs(eax:u32, ebx:ptr[8]:bytes, esi:ptr[0x40]:layout=mitem1_0052d5f8) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=menu_0052d5f8; emu=skip:win32 PeekMessageA")
