#include <gp4/gp4.h>
#include <gp4/flags.h>

// Queues a draw node and draws a two-part text from an item record (esi): the four words +4, +6, +8 and
// +0xa (ebx, eax, ebp, ecx) go into the sorted pool list with 0x00549db9, then the value at the address
// stored at +0xe is loaded at the width selected by the byte +0xd (0x00539944). The script whose id is the
// dword +0x12 is expanded into the scratch buffer 0x00823100 with 0x0054d798, the two bytes 6 and 7 follow,
// and the script with id (loaded value + 0x64a) is expanded after them. The buffer is drawn with
// 0x0054d211 (ebx = the mean of the words +4 and +8 was pushed over the load and popped before the draw).
// pushal/popal restore every register; the flags are those 0x0054d211 leaves.
// FUNCTION: GP4 0x0053c226
void __cdecl FUN_0053c226(gp4::Regs* r) {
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

    c.esi = GP4_FIELD(uint32_t, record, 0x12);
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054d798, c);
    GP4_FIELD(uint8_t, c.edi, 0) = 6u;
    GP4_FIELD(uint8_t, c.edi, 1) = 7u;
    c.edi += 2u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, 0x64au));
    c.eax += 0x64au;
    c.esi = c.eax;
    gp4::call_regs(0x0054d798, c);

    c.ebx = middle;
    c.esi = 0x00823100u;
    gp4::call_regs(0x0054d707, c);
    gp4::call_regs(0x0054d211, c);
    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);

    r->eflags = c.eflags;
}
GP4_IMPL(0x0053c226, FUN_0053c226, "regs(esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16,0xd:u8[0..3],0xe:ptr[8]:{0:u8{=0,1,2,5,0x20,0x40}},0x12:u32[0..0xc3f]}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211+script_all_00835846")
