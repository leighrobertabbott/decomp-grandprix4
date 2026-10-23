#include <gp4/gp4.h>
#include <gp4/flags.h>

// Releases one memory-block descriptor (0x28 bytes, edx): only a record whose byte +0xd has bit 0x80 set
// and bit 0x40 clear is released. It logs "Releasing block : <name at +0x18>\r\n" (the text is built at
// 0x00823100 with the string expander 0x0054d7c0 and written by Log_Write 0x005373bf), then
// GlobalHandle(+0x14) (thunk 0x005a4924) and, when that returns a handle, GlobalFree(handle) (thunk
// 0x005a48d6). A missing handle or a non-NULL GlobalFree result logs "Memory ext free failed" and shows the
// warning box "Memory release failed" / "Error" (0x0054c257). Whatever happened, +0xd, +0x10 and +0x14 are
// cleared. pushal/popal restore every register, so only the flags remain: those of the `test` that skipped
// the record, of the last `or eax, eax`, or what the warning box routine leaves.
// FUNCTION: GP4 0x00537918
void __cdecl FUN_00537918(gp4::Regs* r) {
    uint8_t* record = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->edx));

    const uint8_t state = GP4_FIELD(uint8_t, record, 0xd);
    if ((state & 0x80u) == 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(state & 0x80u));
        return;
    }
    if ((state & 0x40u) != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(state & 0x40u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    {
        // pushal; push name; text = "Releasing block : " + name + CR LF; Log_Write; popal
        gp4::Regs t = c;
        const uint32_t name = c.edx + 0x18u;
        t.eax = name;
        t.esi = 0x00829ac3u;
        t.edi = 0x00823100u;
        gp4::call_regs(0x0054d7c0, t);
        t.esi = name;
        gp4::call_regs(0x0054d7c0, t);
        uint8_t* cursor = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(t.edi));
        cursor[0] = 0x0du;
        cursor[1] = 0x0au;
        cursor[2] = 0u;
        t.esi = 0x00823100u;
        gp4::call_regs(0x005373bf, t);
    }

    const uint32_t keep_ebx = c.ebx;
    const uint32_t keep_ecx = c.ecx;
    const uint32_t keep_edx = c.edx;

    c.eax = GP4_FIELD(uint32_t, record, 0x14);
    const uint32_t handle_args[1] = {c.eax};
    gp4::call_regs_stdcall(0x005a4924, c, handle_args);
    c.edx = keep_edx;
    c.ecx = keep_ecx;
    c.ebx = keep_ebx;
    uint32_t arith = gp4::flags::logic32(c.eax);
    bool failed = (c.eax == 0u);
    if (!failed) {
        const uint32_t free_args[1] = {c.eax};
        gp4::call_regs_stdcall(0x005a48d6, c, free_args);
        c.edx = keep_edx;
        c.ecx = keep_ecx;
        c.ebx = keep_ebx;
        arith = gp4::flags::logic32(c.eax);
        failed = (c.eax != 0u);
    }
    c.eflags = gp4::flags::merge(c.eflags, arith);

    if (failed) {
        {
            // push edx; pushal; Log_Write("Memory ext free failed"); popal
            gp4::Regs t = c;
            t.esi = 0x00829ad9u;
            gp4::call_regs(0x005373bf, t);
        }
        const uint32_t box_args[2] = {0x008297aeu, 0x008297c4u};
        gp4::call_regs_stdcall(0x0054c257, c, box_args);
        c.edx = keep_edx;
        arith = c.eflags;
    }

    GP4_FIELD(uint8_t, record, 0xd) = 0u;
    GP4_FIELD(uint32_t, record, 0x10) = 0u;
    GP4_FIELD(uint32_t, record, 0x14) = 0u;

    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x00537918, FUN_00537918, "regs(edx:ptr[0x40]:{0xd:u8{=0,0x40,0x80,0xc0,0x80,0x80,0xff}, 0x10:u32, 0x14:u32{=0,1,2,0x1234}, 0x18*16/1:u8{=0x41,0x42,0x20,0x30,0}}) -> (cf, pf, af, zf, sf, of); gfields={0x00829778:u8{=0xff,0xff,0xff,0}, 0x00829777:u8{=0,1,2,2}, 0x00829779:u8{=0xff,0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}")
