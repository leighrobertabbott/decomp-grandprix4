#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws one entry (eax = its index, negative = none) of the 0x20-byte record table at 0x00830bb4 as a text row.
// The record address goes to [0x00831553]. Three columns are drawn with the text drawer 0x00546189 into the
// scratch buffer 0x00823100, each preceded by a cursor position push (0x005462cb with 8 / 0x10 / 0x20) and
// the first and third also by a GDI object select (0x00546636 with [0x00b1bf24] / [0x00b1bf2c]):
// 1. the script text 0x351 followed by the byte +7 as a number (decimal formatter 0x0054642c, bh = 0,
//    bl = 0x16);
// 2. the dword +0x10 as a race time (0x00545d7f, ebp = 0);
// 3. when the byte +9 is set, the 8-byte name at +0x14, copied up to a character that is not above 0x20 (a
//    character below 0x20 ends the copy without being stored); otherwise the byte +0xf as an hour-style
//    number (reduced by 12 when it is above 12), '.', then the byte +0xe, both padded to width 2 (bh = 0x40,
//    bl = 0x16, cl = 2).
// Every register comes back as the last callee leaves it; the flags are those of the final drawer call.
// FUNCTION: GP4 0x00543f13
void __cdecl FUN_00543f13(gp4::Regs* r) {
    if (static_cast<int32_t>(r->eax) < 0) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(r->eax));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = c.eax * 0x20u + 0x00830bb4u;
    GP4_GLOBAL(uint32_t, 0x00831553) = c.eax;

    const uint32_t cursor8[1] = {8u};
    gp4::call_regs_stdcall(0x005462cb, c, cursor8);
    const uint32_t select1[1] = {GP4_GLOBAL(uint32_t, 0x00b1bf24)};
    gp4::call_regs_stdcall(0x00546636, c, select1);

    c.edi = 0x00823100u;
    c.esi = 0x351u;
    gp4::call_regs(0x0054d798, c);
    c.eax = GP4_FIELD(uint8_t, GP4_GLOBAL(uint32_t, 0x00831553), 7);
    c.ebx = (c.ebx & 0xffff0000u) | 0x0016u;
    gp4::call_regs(0x0054642c, c);
    c.esi = 0x00823100u;
    gp4::call_regs(0x00546189, c);

    const uint32_t cursor10[1] = {0x10u};
    gp4::call_regs_stdcall(0x005462cb, c, cursor10);
    c.eax = GP4_FIELD(uint32_t, GP4_GLOBAL(uint32_t, 0x00831553), 0x10);
    c.ebp = 0xffffffffu;
    c.edi = 0x00823100u;
    c.ebp = 0u;
    gp4::call_regs(0x00545d7f, c);
    c.esi = 0x00823100u;
    gp4::call_regs(0x00546189, c);

    const uint32_t cursor20[1] = {0x20u};
    gp4::call_regs_stdcall(0x005462cb, c, cursor20);
    const uint32_t select2[1] = {GP4_GLOBAL(uint32_t, 0x00b1bf2c)};
    gp4::call_regs_stdcall(0x00546636, c, select2);

    c.eax = GP4_GLOBAL(uint32_t, 0x00831553);
    const uint32_t present = GP4_FIELD(uint8_t, c.eax, 9);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(present, 0u));
    if (present != 0u) {
        c.esi = GP4_GLOBAL(uint32_t, 0x00831553) + 0x14u;
        c.edi = 0x00823100u;
        c.ecx = 8u;
        uint32_t ch;
        for (;;) {
            ch = GP4_FIELD(uint8_t, c.esi, 0);
            c.esi += 1u;
            c.eax = (c.eax & 0xffffff00u) | ch;
            if (ch >= 0x20u) {
                GP4_FIELD(uint8_t, c.edi, 0) = static_cast<uint8_t>(ch);
                c.edi += 1u;
            }
            c.ecx -= 1u;
            if (ch <= 0x20u) {
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(ch, 0x20u));
                break;
            }
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.ecx));
            if (c.ecx == 0u) {
                break;
            }
        }
        GP4_FIELD(uint8_t, c.edi, 0) = 0;
    } else {
        c.edi = 0x00823100u;
        c.eax = GP4_FIELD(uint8_t, GP4_GLOBAL(uint32_t, 0x00831553), 0xf);
        c.esi = 0x43u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xcu));
        if (c.eax >= 0xcu) {
            c.esi = 0x44u;
            if (c.eax != 0xcu) {
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xcu));
                c.eax -= 0xcu;
            }
        }
        c.ebx = (c.ebx & 0xffff0000u) | 0x4016u;
        c.ecx = (c.ecx & 0xffffff00u) | 2u;
        gp4::call_regs(0x0054642c, c);
        c.eax = (c.eax & 0xffffff00u) | 0x2eu;
        GP4_FIELD(uint8_t, c.edi, 0) = 0x2e;
        c.edi += 1u;
        c.eax = GP4_FIELD(uint8_t, GP4_GLOBAL(uint32_t, 0x00831553), 0xe);
        c.ebx = (c.ebx & 0xffff0000u) | 0x4016u;
        c.ecx = (c.ecx & 0xffffff00u) | 2u;
        gp4::call_regs(0x0054642c, c);
    }
    c.esi = 0x00823100u;
    gp4::call_regs(0x00546189, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00543f13, FUN_00543f13, "regs(eax:i32[-1..3], ebx:u32, ecx:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846+cursor_00545f09+surf_0054654a; gfields={0x00830bbb*4/0x20:u8{=0,1,5,0x7f,0xff}, 0x00830bbd*4/0x20:u8{=0,1,2}, 0x00830bc2*4/0x20:u8{=0,5,0x3b}, 0x00830bc3*4/0x20:u8{=0,5,0xb,0xc,0xd,0x17}, 0x00830bc4*4/0x20:u32{=0,1,60000,3661001,0x3e80000}, 0x00830bc8*4/0x20:u32{=0x41424344,0x41424300,0x41204344,0x20202020,0,0x01020304}, 0x00830bcc*4/0x20:u32{=0x45464748,0x45464700,0x45204748}}")
