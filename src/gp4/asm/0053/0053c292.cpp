#include <gp4/gp4.h>
#include <gp4/flags.h>

// Queues a draw node and draws a text from an item record (esi): the four words +4, +6, +8 and +0xa
// (ebx, eax, ebp, ecx) go into the sorted pool list with 0x00549db9, then the dword at the address stored
// at +0xe is loaded at the width selected by the byte +0xd (0x00539944), the dword +0x12 is added to it and
// the sum is the text pointer drawn by 0x0054d211. The mean of the words +4 and +8 (ebx) is pushed over
// the load and popped before the draw. pushal/popal restore every register; the flags are those 0x0054d211
// leaves, computed from the `add eax, [esi + 0x12]` that precedes it.
// FUNCTION: GP4 0x0053c292
void __cdecl FUN_0053c292(gp4::Regs* r) {
    const uint32_t record = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 0xa);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x00531b3d, c);
    gp4::call_regs(0x0054d70a, c);

    const uint32_t middle = (c.ebx + c.ebp) >> 1;
    c.ebx = GP4_FIELD(uint32_t, record, 0xe);
    gp4::call_regs(0x00539944, c);

    const uint32_t offset = GP4_FIELD(uint32_t, record, 0x12);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, offset));
    c.eax += offset;
    c.esi = c.eax;
    c.ebx = middle;
    gp4::call_regs(0x0054d707, c);
    gp4::call_regs(0x0054d211, c);

    r->eflags = c.eflags;
}
GP4_IMPL(0x0053c292, FUN_0053c292, "regs(esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16,0xd:u8[0..3],0xe:ptr[8]:{0:u8{=0}},0x12:ptr[0x20]:u8{=0x20,0x41,0x42,0x30,0}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211")
