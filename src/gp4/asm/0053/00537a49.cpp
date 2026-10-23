#include <gp4/gp4.h>
#include <gp4/flags.h>

// Loads the file of a block descriptor record (edx: +0 = buffer capacity, +4 = file name, +8 = flag dword,
// +0xc = drive selector byte, +0x14 = destination buffer). The drive selector goes through the directory
// change 0x005367d8 (which can leave a different edx behind, so the record pointer is the edx it returns); then
// 0x005364c5 reads the whole file (esi = name, ecx = capacity, edi = buffer) and returns CF set on failure. Success
// sets bit 4 of the byte +0xd and returns with the flags of that `or` (clc over them). On failure, flag 0x4000
// of +8 clear sets flag 0x8000 and returns CF set (stc over the flags of the `or`); flag 0x4000 set builds
// "Unable to load file: <name>" in the scratch buffer 0x00823100 with the string expander 0x0054d7c0, shows it with
// GP_MessageBoxWarn ("Error") and jumps through the handler pointer stored (unaligned) at [0x008334d7].
// FUNCTION: GP4 0x00537a49
void __cdecl FUN_00537a49(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = GP4_FIELD(uint8_t, r->edx, 0xc);
    gp4::call_regs(0x005367d8, c);

    const uint32_t record = c.edx;
    c.esi = GP4_FIELD(uint32_t, record, 4);
    c.ecx = GP4_FIELD(uint32_t, record, 0);
    c.edi = GP4_FIELD(uint32_t, record, 0x14);
    gp4::call_regs(0x005364c5, c);
    c.edx = record;

    if ((c.eflags & gp4::CF) == 0u) {
        const uint8_t updated = static_cast<uint8_t>(GP4_FIELD(uint8_t, record, 0xd) | 0x10u);
        GP4_FIELD(uint8_t, record, 0xd) = updated;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(updated));
    } else {
        const uint32_t flagWord = GP4_FIELD(uint32_t, record, 8);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(flagWord & 0x4000u));
        if ((flagWord & 0x4000u) == 0u) {
            const uint32_t updated = flagWord | 0x8000u;
            GP4_FIELD(uint32_t, record, 8) = updated;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(updated)) | gp4::CF;
        } else {
            c.edi = 0x00823100u;
            c.esi = 0x0082980au;
            gp4::call_regs(0x0054d7c0, c);
            c.esi = GP4_FIELD(uint32_t, c.edx, 4);
            gp4::call_regs(0x0054d7c0, c);
            const uint32_t warnArgs[2] = {0x00823100u, 0x008297c4u};
            gp4::call_regs_stdcall(0x0054c257, c, warnArgs);
            gp4::call_regs(GP4_GLOBAL(uint32_t, 0x008334d7), c);
        }
    }

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00537a49, FUN_00537a49, "regs(edx:ptr[0x40]:{0:u32{=0,0x10,0x100,0x1000}, 4:ptr[0x40]:u8{=0x41,0x42,0x2e,0x74,0x78,0x74,0x5c,0}, 8:u32{=0,0x2000,0x4000,0x6000,0x8000}, 0xc:u8{=0,1,0x7f,0x80,0xff}, 0x14:ptr[0x1100]:bytes}) -> (eax, ecx, edx, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x008334d7:u32{=0x0054e232}, 0x008339ae:u8{=0,1,0x7f,0x80,0xff}, 0x0081ea2c:u8{=0,0xff}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x0081ea40:u32{=0,0,1}, 0x007aafd3:u8{=0,1,2}, 0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x008293ec:u32{=0xffffffff,0,1}, 0x008293f4:u32[0..0x3ff], 0x008293f8:u32[0..0x3ff], 0x0081ea08*26/1:u8{=0,1,2,3,4,6,7,8,9,10,11,12,13,14,15}}")
