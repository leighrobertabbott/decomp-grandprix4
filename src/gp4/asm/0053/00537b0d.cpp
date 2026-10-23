#include <gp4/gp4.h>
#include <gp4/flags.h>

// Logs two more fields of a block descriptor (edx = a record of the 0x28-byte table at 0x00829840): the line
// "Allocated Size: <dword at +0x10>\r\n" and the line "Address: <dword at +0x14>\r\n". Each is built in the
// scratch buffer 0x00823100 with the string expander 0x0054d7c0 and the decimal formatter 0x0054642c (bh = 0:
// plain unsigned) and written with Log_Write (0x005373bf). Each half is wrapped in pushal/popal, so every
// general register comes back as it was except eax, which holds the dword loaded from [edx + 0x14] after
// the first half. The flags are those the last Log_Write call leaves (popal does not restore them).
// FUNCTION: GP4 0x00537b0d
void __cdecl FUN_00537b0d(gp4::Regs* r) {
    const uint32_t record = r->edx;
    const uint32_t allocatedSize = GP4_FIELD(uint32_t, record, 0x10);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    // mov eax, [edx + 0x10]; pushal
    c.eax = allocatedSize;
    c.esi = 0x00829b09u;
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, c);
    c.eax = allocatedSize;
    c.ebx &= 0xffff00ffu;
    gp4::call_regs(0x0054642c, c);
    GP4_FIELD(uint8_t, c.edi, 0) = 0x0du;
    GP4_FIELD(uint8_t, c.edi, 1) = 0x0au;
    GP4_FIELD(uint8_t, c.edi, 2) = 0u;
    c.esi = 0x00823100u;
    gp4::call_regs(0x005373bf, c);

    // popal
    c.ebx = r->ebx;
    c.ecx = r->ecx;
    c.edx = r->edx;
    c.esi = r->esi;
    c.edi = r->edi;
    c.ebp = r->ebp;

    // mov eax, [edx + 0x14]; pushal
    const uint32_t address = GP4_FIELD(uint32_t, record, 0x14);
    c.eax = address;
    c.esi = 0x00829b1au;
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, c);
    c.eax = address;
    c.ebx &= 0xffff00ffu;
    gp4::call_regs(0x0054642c, c);
    GP4_FIELD(uint8_t, c.edi, 0) = 0x0du;
    GP4_FIELD(uint8_t, c.edi, 1) = 0x0au;
    GP4_FIELD(uint8_t, c.edi, 2) = 0u;
    c.esi = 0x00823100u;
    gp4::call_regs(0x005373bf, c);

    // popal: only eax (the address) and the flags differ from the entry state
    r->eax = address;
    r->eflags = c.eflags;
}
GP4_IMPL(0x00537b0d, FUN_00537b0d, "regs(edx:ptr[0x40]:{0x10:u32{0,1,5,100,12345,0x7fffffff,0x80000000,0xffffffff}, 0x14:u32{0,1,9,1000,0x400000,0x00823100,0x7fffffff,0xffffffff}}) -> (eax, cf, pf, af, zf, sf, of); gfields={0x00829778:u8{=0xff,0xff,0xff,0}, 0x00829777:u8{=0,1,2,2}, 0x00829779:u8{=0xff,0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}}")
