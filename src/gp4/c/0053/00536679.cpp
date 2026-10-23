#include <gp4/gp4.h>
#include <gp4/flags.h>

#pragma pack(push, 1)
// The current file record [0x00826d11] (an unaligned pointer global): the file name at +0, a size window in
// the dwords +0x40 (set here), +0x44 and +0x48, and two mode bytes at +0x53 / +0x54 (0xff = adjust the size).
struct FileRecord_00826d11 {
    uint8_t Name00[0x40];
    int32_t Unknown40;
    int32_t Unknown44;
    int32_t Unknown48;
    uint8_t Unknown4c[7];
    uint8_t Mode53;
    uint8_t Mode54;
};
#pragma pack(pop)

static inline FileRecord_00826d11* CurrentFileRecord() {
    return reinterpret_cast<FileRecord_00826d11*>(static_cast<uintptr_t>(GP4_GLOBAL(uint32_t, 0x00826d11)));
}

// Opens the current file record's file for reading, checks its size against the record's window (and, when
// the record's mode byte +0x53 is 0xff, the 0x20-byte header read into 0x00826d25 for the magic 0xabadfeed
// with bit 7 of the byte after it) and deletes it. The outcome code goes to [0x00824566] (0 = deleted,
// 2 = open failed, 3 = size error, 4 = size outside the window, 5 = header read failed, 0x19 = bad magic,
// 0x18 = delete failed); a failure also shows the message record 0x008293c0 (text id 0x2e6 + code) through
// 0x0053c8c8. Registers: edx = the file name pointer, edi = the record once it is loaded; ebx/ecx are
// bracketed around the Win32 calls; eax/esi and the flags thread out of the callees.
// FUNCTION: GP4 0x00536679
void __cdecl FUN_00536679(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    uint32_t status;
    c.edx = GP4_GLOBAL(uint32_t, 0x00826d11);
    const uint32_t handle = gp4::stdcall_<0x005a48b8, uint32_t>(c.edx, 0x80000000u, 0u, 0u, 3u, 0x80u, 0u);
    c.eax = handle;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(handle, 0xffffffffu));
    if (handle == 0xffffffffu) {
        status = 2u;
    } else {
        GP4_GLOBAL(uint32_t, 0x0081ea28) = handle;
        GP4_GLOBAL(uint8_t, 0x0081ea2c) = 0xffu;
        gp4::call_regs(0x0053644d, c);
        if ((c.eflags & gp4::flags::CF) != 0u) {
            status = 3u;
        } else {
            c.edi = GP4_GLOBAL(uint32_t, 0x00826d11);
            FileRecord_00826d11* rec = CurrentFileRecord();
            int32_t size = static_cast<int32_t>(c.eax);
            if (rec->Mode54 == 0xffu) {
                size -= 4;
            }
            if (rec->Mode53 == 0xffu) {
                size -= 0x20;
            }
            c.eax = static_cast<uint32_t>(size);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, static_cast<uint32_t>(rec->Unknown48)));
            if (size > rec->Unknown48) {
                status = 4u;
            } else {
                rec->Unknown40 = size;
                bool pass = true;
                status = 0u;
                if (rec->Mode53 == 0xffu) {
                    const uint32_t ok = gp4::stdcall_<0x005a48f4, uint32_t>(GP4_GLOBAL(uint32_t, 0x0081ea28), 0x00826d25u, 0x20u, 0x0081ea38u, 0u);
                    c.eax = ok;
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(ok, 1u));
                    if (ok != 1u) {
                        status = 5u;
                        pass = false;
                    } else {
                        const uint32_t magic = GP4_GLOBAL(uint32_t, 0x00826d25);
                        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(magic, 0xabadfeedu));
                        if (magic != 0xabadfeedu) {
                            status = 0x19u;
                            pass = false;
                        } else {
                            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(GP4_GLOBAL(uint8_t, 0x00826d29) & 0x80u));
                            if ((GP4_GLOBAL(uint8_t, 0x00826d29) & 0x80u) == 0u) {
                                c.eax = static_cast<uint32_t>(rec->Unknown40);
                                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, static_cast<uint32_t>(rec->Unknown44)));
                                if (rec->Unknown40 < rec->Unknown44) {
                                    status = 4u;
                                    pass = false;
                                }
                            }
                        }
                    }
                } else {
                    c.eax = static_cast<uint32_t>(rec->Unknown40);
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, static_cast<uint32_t>(rec->Unknown44)));
                    if (rec->Unknown40 < rec->Unknown44) {
                        status = 4u;
                        pass = false;
                    }
                }
                if (pass) {
                    gp4::call_regs(0x0053646a, c);
                    c.edx = GP4_GLOBAL(uint32_t, 0x00826d11);
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.edx, 0u));
                    const uint32_t deleted = gp4::stdcall_<0x005a4942, uint32_t>(c.edx);
                    c.eax = deleted;
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(deleted, 1u));
                    if (deleted == 1u) {
                        GP4_GLOBAL(uint8_t, 0x00824566) = 0u;
                        *r = c;
                        return;
                    }
                    status = 0x18u;
                }
            }
        }
    }

    GP4_GLOBAL(uint8_t, 0x00824566) = static_cast<uint8_t>(status);
    gp4::call_regs(0x0053646a, c);
    c.esi = 0x008293c0u;
    c.eax = GP4_GLOBAL(uint8_t, 0x00824566) + 0x2e6u;
    GP4_FIELD(uint32_t, c.esi, 0x10) = c.eax;
    gp4::call_regs(0x0053c8c8, c);
    *r = c;
}
GP4_IMPL(0x00536679, FUN_00536679, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00826d11:ptr[0x60]:{0:u8{=0x61,0x62,0x2e},0x40:i32{=0,0x10,0x40,0x100,0x1000,0x7fffffff},0x44:i32{=0,0x10,0x40,0x1000,0x7fffffff},0x48:i32{=0,0x20,0x100,0x1000,0x7fffffff},0x53:u8{=0,0xff},0x54:u8{=0,0xff}}, 0x00a562e9:u8{=0}, 0x00826d25:u32{=0xabadfeed,0}, 0x00826d29:u8{=0,0x80}, 0x008293c4:i32{=-1,0}, 0x008293cc:u32[0..0x3ff], 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}")
