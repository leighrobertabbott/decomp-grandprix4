#include <gp4/gp4.h>
#include <gp4/flags.h>

// MSVC would fold (cell - 0x007c2a48) + 0x007c2a5e into one constant offset and hide both globals.
static __declspec(noinline) uint32_t byteIndex(uint32_t cell, uint32_t base) {
    return cell - base;
}

// Draws one driver-box widget for the record (esi): the words +4 (x) and +6 (y) are queued as the sorted-pool
// rectangle (x, y, x + 0xb2, y + 0xae) with 0x00549db9; the frame cell hand-off 0x0052800e then runs for a
// frame number built from [0x00823690], the dword +0x2a and bit 7 of the byte +0x1f; when the byte +0xc equals
// [0x0082fd45] the colour word 0x4200 is stored with 0x00531af4. A second colour word, 0x2108, is stored for the
// inner box (x + 0x10, y + 0x8f), the byte of the table at 0x007c2a5e selected by the driver cell [esi+0xe]
// (a pointer into the 22 flag bytes at 0x007c2a48) is written as a decimal number at 0x00823100 (0x0054dac1) and
// printed with 0x0054d211, and the routine ends with another 0x0052800e hand-off whose frame number is the dword
// that [esi+0x26] points to. 0x0054a1d7, 0x00531b36, 0x00531b2b, 0x00531b2e, 0x0054d70a and 0x0054d707 are bare
// `ret`s. pushal/popal restore every register; the flags are those the last 0x0052800e call leaves.
// FUNCTION: GP4 0x0052d418
void __cdecl FUN_0052d418(gp4::Regs* r) {
    const uint32_t record = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t x = GP4_FIELD(uint16_t, record, 4);
    const uint32_t y = GP4_FIELD(uint16_t, record, 6);
    c.ebx = x;
    c.eax = y;
    c.ebp = x + 0xb2u;
    c.ecx = y + 0xaeu;
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x0054a1d7, c);

    c.ebp = x + 0x88u;
    c.ecx = y + 0x88u;
    c.edx = 0xa7u;
    gp4::call_regs(0x00531b36, c);

    c.ebx = x + 4u;
    c.eax = y + 4u;
    c.ebp = c.ebp - 4u;
    c.ecx = c.ecx - 4u;
    uint32_t frame = (((GP4_GLOBAL(uint32_t, 0x00823690) << 1) + GP4_FIELD(uint32_t, record, 0x2a)) << 1) + 0x1bdu;
    if ((GP4_FIELD(uint8_t, record, 0x1f) & 0x80u) != 0u) {
        frame += 1u;
    }
    c.edx = frame;
    gp4::call_regs(0x0052800e, c);

    if (GP4_FIELD(uint8_t, record, 0xc) == GP4_GLOBAL(uint8_t, 0x0082fd45)) {
        const uint32_t kept = c.eax;
        c.eax = 0x4200u;
        gp4::call_regs(0x00531af4, c);
        c.eax = kept;
        gp4::call_regs(0x00531b2b, c);
    }

    c.ebx = x + 0x10u;
    c.eax = y + 0x8fu;
    c.ebp = c.ebx + 0x20u;
    c.ecx = c.eax + 0x14u;
    {
        const uint32_t kept = c.eax;
        c.eax = 0x2108u;
        gp4::call_regs(0x00531af4, c);
        c.eax = kept;
    }
    gp4::call_regs(0x00531b2e, c);
    gp4::call_regs(0x0054d70a, c);

    c.ebx = (c.ebx + c.ebp) >> 1;
    const uint32_t index = byteIndex(GP4_FIELD(uint32_t, record, 0xe), 0x007c2a48u);
    c.eax = GP4_ARRAY(uint8_t, 0x007c2a5e)[index];
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054dac1, c);

    c.esi = 0x00823100u;
    gp4::call_regs(0x0054d707, c);
    gp4::call_regs(0x0054d211, c);
    c.esi = record;

    c.ebx = x + 0x5au;
    c.eax = y + 0x5au;
    c.edx = GP4_FIELD(uint32_t, GP4_FIELD(uint32_t, record, 0x26), 0);
    gp4::call_regs(0x0052800e, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052d418, FUN_0052d418, "regs(esi:ptr[0x40]:{4:u16,6:u16,0xc:u8{=1,2,3},0xe:u32[0x7c2a48..0x7c2a5d],0x1f:u8{=0,0x80,0x7f,0xff},0x26:ptr[8]:{0:u32[0..1000]},0x2a:u32{=0,1,2,3,10}}, edi:ptr[8]:bytes) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211+slots_005388ed+cells_00527eae+slot8_005388ba; gfields={0x00823690:i32{=0,1,2,3}, 0x0081cd90:u8{=0,1}, 0x0082fd45:u8{=1,2,3}, 0x007c2a5e*22/1:u8}")
