#include <gp4/gp4.h>
#include <gp4/flags.h>

// Logs one block descriptor (edx = a record of the 0x28-byte table at 0x00829840): the line
// "Block name: <name at +0x18>\r\n" and the line "Size: <dword at +0>\r\n" are each built in the scratch
// buffer 0x00823100 with the string expander 0x0054d7c0 (and the decimal formatter 0x0054642c, bh = 0:
// plain unsigned) and written with Log_Write (0x005373bf). Each half is wrapped in pushal/popal, so every
// general register comes back as it was except eax, which holds the size loaded from [edx] between the
// halves. The flags are those the last Log_Write call leaves (popal does not restore them).
// FUNCTION: GP4 0x00537aa8
void __cdecl FUN_00537aa8(gp4::Regs* r) {
    const uint32_t record = r->edx;
    const uint32_t nameAddr = record + 0x18u;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    // mov eax, edx; add eax, 0x18; pushal
    c.eax = nameAddr;
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(record, 0x18u));

    c.esi = 0x00829af2u;
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, c);
    c.esi = nameAddr;
    gp4::call_regs(0x0054d7c0, c);
    GP4_FIELD(uint8_t, c.edi, 0) = 0x0du;
    GP4_FIELD(uint8_t, c.edi, 1) = 0x0au;
    GP4_FIELD(uint8_t, c.edi, 2) = 0u;
    c.esi = 0x00823100u;
    gp4::call_regs(0x005373bf, c);

    // popal
    c.eax = nameAddr;
    c.ebx = r->ebx;
    c.ecx = r->ecx;
    c.edx = r->edx;
    c.esi = r->esi;
    c.edi = r->edi;
    c.ebp = r->ebp;

    // mov eax, [edx]; pushal
    const uint32_t size = GP4_FIELD(uint32_t, record, 0);
    c.eax = size;

    c.esi = 0x00829b02u;
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, c);
    c.eax = size;
    c.ebx &= 0xffff00ffu;
    gp4::call_regs(0x0054642c, c);
    GP4_FIELD(uint8_t, c.edi, 0) = 0x0du;
    GP4_FIELD(uint8_t, c.edi, 1) = 0x0au;
    GP4_FIELD(uint8_t, c.edi, 2) = 0u;
    c.esi = 0x00823100u;
    gp4::call_regs(0x005373bf, c);

    // popal: only eax (the size) and the flags differ from the entry state
    r->eax = size;
    r->eflags = c.eflags;
}
GP4_IMPL(0x00537aa8, FUN_00537aa8, "regs(edx:ptr[0x40]:{0:u32{0,1,5,100,12345,0x7fffffff,0x80000000,0xffffffff}, 0x18*16/1:u8{=0,0x41,0x42,0x61,0x20,0x30,0x39,0x5f}}) -> (eax, cf, pf, af, zf, sf, of); gfields={0x00829778:u8{=0xff,0xff,0xff,0}, 0x00829777:u8{=0,1,2,2}, 0x00829779:u8{=0xff,0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}}")
