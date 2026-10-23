#include <gp4/gp4.h>
#include <gp4/flags.h>

// Adds up the sizes of the pending block descriptors (0x28 bytes from 0x00829840 up to the record whose first
// dword is -1) into [0x00829838]. A record counts when neither flag 0x8000 (dword +8) nor the in-use bit 7 of
// byte +0xd is set and 0x00537e1b reports a flag of the current level (eax = -1); when its flag 0x1000 is set the
// file is looked up first (0x005379b7, which stores the file size in dword +0): a failure (CF) marks the record
// 0x8000 and leaves it out. The total is then logged as "Disk requirement is : <n>\r\n" (0x0054d7c0, the decimal
// formatter 0x0054642c and Log_Write). pushal/popal restore every register; the flags are Log_Write's.
// FUNCTION: GP4 0x00537b80
void __cdecl FUN_00537b80(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint32_t, 0x00829838) = 0u;
    c.edx = 0x00829840u;
    while (GP4_FIELD(uint32_t, c.edx, 0) != 0xffffffffu) {
        if ((GP4_FIELD(uint32_t, c.edx, 8) & 0x8000u) == 0u && (GP4_FIELD(uint8_t, c.edx, 0xd) & 0x80u) == 0u) {
            gp4::call_regs(0x00537e1b, c);
            if (c.eax == 0xffffffffu) {
                bool counted = true;
                if ((GP4_FIELD(uint32_t, c.edx, 8) & 0x1000u) != 0u) {
                    gp4::call_regs(0x005379b7, c);
                    if ((c.eflags & gp4::CF) != 0u) {
                        GP4_FIELD(uint32_t, c.edx, 8) |= 0x8000u;
                        counted = false;
                    }
                }
                if (counted) {
                    GP4_GLOBAL(uint32_t, 0x00829838) += GP4_FIELD(uint32_t, c.edx, 0);
                }
            }
        }
        c.edx += 0x28u;
    }

    gp4::Regs t = c;
    t.eax = GP4_GLOBAL(uint32_t, 0x00829838);
    t.esi = 0x00829b34u;
    t.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, t);
    t.ebx = t.ebx & 0xffff00ffu;
    gp4::call_regs(0x0054642c, t);
    GP4_FIELD(uint8_t, t.edi, 0) = 0x0du;
    GP4_FIELD(uint8_t, t.edi, 1) = 0x0au;
    GP4_FIELD(uint8_t, t.edi, 2) = 0u;
    t.esi = 0x00823100u;
    gp4::call_regs(0x005373bf, t);
    r->eflags = gp4::flags::merge(r->eflags, t.eflags);
}
GP4_IMPL(0x00537b80, FUN_00537b80, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x00829840*3/0x28:u32{=0,1,0x10,0x1000,0xffffffff}, 0x008298b8:u32{=0xffffffff}, 0x00829844*3/0x28:ptr[0x40]:u8{=0x41,0x42,0x2e,0x74,0x78,0x74,0x5c,0}, 0x00829848*3/0x28:u32{=0,0x800,0x1800,0x8000,0x8800,0x900,0x1900,0x100,0x1000,0xa00,0xc00}, 0x0082984c*3/0x28:u8{=0,1,0x7f,0x80,0xff}, 0x0082984d*3/0x28:u8{=0,0,0x80,0x40}, 0x0081e5c4:u32{=0,0x20,0x21,0x30,0x31,0x40,0x41,0x100}, 0x00829778:u8{=0xff,0xff,0xff,0}, 0x00829777:u8{=0,1,2,2}, 0x00829779:u8{=0xff,0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}, 0x0081ea2c:u8{=0,0xff}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}")
