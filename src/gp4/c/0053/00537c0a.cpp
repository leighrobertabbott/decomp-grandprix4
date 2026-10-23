#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal; esi = text; call Log_Write; popal: the registers come back, the flags are Log_Write's.
static inline void LogText(gp4::Regs& c, uint32_t text) {
    gp4::Regs t = c;
    t.esi = text;
    gp4::call_regs(0x005373bf, t);
    c.eflags = t.eflags;
}

// pushal; push eax; esi = text; edi = 0x00823100; call 0x0054d7c0 (expand the text); pop eax; bh = 0;
// call 0x0054642c (append the decimal of eax); append CR LF NUL; esi = 0x00823100; call Log_Write; popal.
static inline void LogNumber(gp4::Regs& c, uint32_t text) {
    const uint32_t number = c.eax;
    gp4::Regs t = c;
    t.esi = text;
    t.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, t);
    t.eax = number;
    t.ebx = t.ebx & 0xffff00ffu;
    gp4::call_regs(0x0054642c, t);
    GP4_FIELD(uint8_t, t.edi, 0) = 0x0du;
    GP4_FIELD(uint8_t, t.edi, 1) = 0x0au;
    GP4_FIELD(uint8_t, t.edi, 2) = 0u;
    t.esi = 0x00823100u;
    gp4::call_regs(0x005373bf, t);
    c.eflags = t.eflags;
}

// Allocates the disk spill file ("f1gptemp.tmp") and reserves room for every pending block descriptor (0x28-byte
// records from 0x00829840 up to the record whose first dword is -1). The file is created (GENERIC_READ|WRITE,
// CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL) through the thunk 0x005a48b8; with a handle other than -1 it is stored in
// [0x0081ea28], the open flags [0x0081ea2c] / [0x008297ad] are set and the running size [0x0082983c] is cleared.
// A record counts when neither flag 0x8000 (dword +8) nor the in-use bit 7 of byte +0xd is set and 0x00537e1b
// reports a flag of the current level (eax = -1 -> not zero): its size (dword +0) is copied to +0x10, 0x00537d36
// extends the spill file by that much and, on success (CF clear), the old position goes to +0x14, byte +0xd becomes
// 0xc0 and "Allocated disk: <size>" is logged; on failure +0x10 is cleared and "Not allocated" is logged. Every
// record is first described by 0x00537aa8. At the end the file is closed (0x0053646a) and "Disk spill file total :
// <[0x0082983c]>" is logged. pushal/popal restore every register; the flags are the last Log_Write's.
// FUNCTION: GP4 0x00537c0a
void __cdecl FUN_00537c0a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    LogText(c, 0x00829b4bu);
    c.eax = 1u;
    gp4::call_regs(0x005367b9, c);

    const uint32_t ebx0 = c.ebx;
    const uint32_t ecx0 = c.ecx;
    const uint32_t edx0 = c.edx;
    const uint32_t openArgs[7] = {0x008297a0u, 0xc0000000u, 0u, 0u, 2u, 0x80u, 0u};
    gp4::call_regs_stdcall(0x005a48b8, c, openArgs);
    c.ebx = ebx0;
    c.ecx = ecx0;
    c.edx = edx0;

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xffffffffu));
    if (c.eax != 0xffffffffu) {
        GP4_GLOBAL(uint32_t, 0x0081ea28) = c.eax;
        GP4_GLOBAL(uint8_t, 0x0081ea2c) = 0xffu;
        GP4_GLOBAL(uint8_t, 0x008297ad) = 0xffu;
        GP4_GLOBAL(uint32_t, 0x0082983c) = 0u;
        c.edx = 0x00829840u;
        for (;;) {
            const uint32_t size = GP4_FIELD(uint32_t, c.edx, 0);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(size, 0xffffffffu));
            if (size == 0xffffffffu) {
                break;
            }
            const uint32_t skipped = GP4_FIELD(uint32_t, c.edx, 8) & 0x8000u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(skipped));
            if (skipped == 0u) {
                gp4::call_regs(0x00537aa8, c);
                const uint32_t inUse = GP4_FIELD(uint8_t, c.edx, 0xd) & 0x80u;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(inUse));
                if (inUse == 0u) {
                    gp4::call_regs(0x00537e1b, c);
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0u));
                    if (c.eax != 0u) {
                        c.eax = GP4_FIELD(uint32_t, c.edx, 0);
                        GP4_FIELD(uint32_t, c.edx, 0x10) = c.eax;
                        gp4::call_regs(0x00537d36, c);
                        if ((c.eflags & gp4::flags::CF) == 0u) {
                            GP4_FIELD(uint32_t, c.edx, 0x14) = c.eax;
                            GP4_FIELD(uint8_t, c.edx, 0xd) = 0xc0u;
                            c.eax = GP4_FIELD(uint32_t, c.edx, 0x10);
                            LogNumber(c, 0x00829b65u);
                        } else {
                            GP4_FIELD(uint32_t, c.edx, 0x10) = 0u;
                            LogText(c, 0x00829b76u);
                        }
                    }
                }
            }
            c.edx += 0x28u;
        }
    }

    gp4::call_regs(0x0053646a, c);
    c.eax = GP4_GLOBAL(uint32_t, 0x0082983c);
    LogNumber(c, 0x00829b86u);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00537c0a, FUN_00537c0a, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x00829840*3/0x28:u32{=0,1,0x10,0x1000,0xffffffff}, 0x008298b8:u32{=0xffffffff}, 0x00829848*3/0x28:u32{=0,0x800,0x1800,0x8000,0x8800,0x900,0x1900,0x100,0x1000,0xa00,0xc00}, 0x0082984d*3/0x28:u8{=0,0,0x80,0x40}, 0x00829858*16/1:u8{=0,0x41,0x42,0x61,0x20,0x30,0x39,0x5f}, 0x00829880*16/1:u8{=0,0x41,0x42,0x61,0x20,0x30,0x39,0x5f}, 0x008298a8*16/1:u8{=0,0x41,0x42,0x61,0x20,0x30,0x39,0x5f}, 0x0081e5c4:u32{=0,0x20,0x21,0x30,0x31,0x40,0x41,0x100}, 0x00829778:u8{=0xff,0xff,0xff,0}, 0x00829777:u8{=0,1,2,2}, 0x00829779:u8{=0xff,0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}, 0x0081ea2c:u8{=0,0xff}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}")
