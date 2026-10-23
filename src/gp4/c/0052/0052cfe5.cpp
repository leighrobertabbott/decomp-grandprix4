#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws a caption box for the record at esi (words +4, +6, +8, +0xa: x0, y0, x1, y1). The label is the
// expansion (string expander 0x0054d7c0) of the 13-byte team entry at 0x007c2d4c + team * 13 into the
// scratch buffer 0x00823100, followed - when the second table entry 0x007c2ddb + team * 13 is not
// empty - by a '-' and the expansion of that entry. The colour 0x1f1f is set (0x0054cc96), the box
// grown by 4 on every side is inserted in the sorted pool list (0x00549db9) and latched as the text
// clip (0x0054cd42; 0x00531b36/0x00531b3d/0x0054d70a/0x0054d707 are bare `ret`s). Then the colour 0x7fff
// is set, the buffer printed (0x0054d211) and the clip cleared (0x0054cd61). The whole body is wrapped
// in pushal/popal, so every register comes back; the flags are those of the final colour setter.
// FUNCTION: GP4 0x0052cfe5
void __cdecl FUN_0052cfe5(gp4::Regs* r) {
    const uint32_t rec = r->esi;
    const uint32_t team = GP4_GLOBAL(uint32_t, 0x00823690);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    // mov edi, 0x823100 ; esi = team * 13 + "ferrari"
    c.edi = 0x00823100u;
    c.esi = team * 0xdu + 0x007c2d4cu;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(team * 0xdu, 0x007c2d4cu));
    gp4::call_regs(0x0054d7c0, c);

    const uint32_t second = team * 0xdu + 0x007c2ddbu;
    c.esi = second;
    const uint8_t first = GP4_FIELD(uint8_t, second, 0);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(first, 0u));
    if (first != 0u) {
        // mov al, '-' ; stosb
        c.eax = (c.eax & 0xffffff00u) | 0x2du;
        GP4_FIELD(uint8_t, c.edi, 0) = 0x2du;
        c.edi += ((c.eflags & 0x400u) != 0u) ? 0xffffffffu : 1u;
        gp4::call_regs(0x0054d7c0, c);
    }

    // pop esi
    c.esi = rec;
    c.eax = 0x1f1fu;
    gp4::call_regs(0x0054cc96, c);

    const uint32_t x0 = GP4_FIELD(uint16_t, rec, 4);
    const uint32_t y0 = GP4_FIELD(uint16_t, rec, 6);
    const uint32_t x1 = GP4_FIELD(uint16_t, rec, 8);
    const uint32_t y1 = GP4_FIELD(uint16_t, rec, 0xa);
    c.ebx = x0;
    c.eax = y0;
    c.ebp = x1;
    c.ecx = y1;

    // pushal ; grow the box by 4 ; insert it and latch the clip ; popal
    gp4::Regs in = c;
    in.ebx = x0 - 4u;
    in.eax = y0 - 4u;
    in.ebp = x1 + 4u;
    in.ecx = y1 + 4u;
    in.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(y1, 4u));
    gp4::call_regs(0x00549db9, in);
    gp4::call_regs(0x0054cd42, in);
    in.edx = 0xa7u;
    gp4::call_regs(0x00531b36, in);
    c.eflags = in.eflags;

    gp4::call_regs(0x00531b3d, c);
    gp4::call_regs(0x0054d70a, c);

    // add ebx, ebp ; shr ebx, 1
    const uint32_t sum = x0 + x1;
    const uint32_t half = sum >> 1;
    c.ebx = half;
    c.eflags = gp4::flags::merge(
        c.eflags, (gp4::flags::logic32(half) & ~gp4::flags::OF) | (sum & 1u) | ((sum >> 31) != 0u ? gp4::flags::OF : 0u));

    c.esi = 0x00823100u;
    gp4::call_regs(0x0054d707, c);
    gp4::call_regs(0x0054d211, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    gp4::cdecl_<0x0054cd61, void>();

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052cfe5, FUN_0052cfe5, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:ptr[0x10]:{4:u16,6:u16,8:u16,0xa:u16}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211; gfields={0x00823690:u32[0..10], 0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
