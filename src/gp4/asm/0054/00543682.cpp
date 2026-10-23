#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws one datalog channel row for the 0x20-byte record at edi (edi == -1: nothing, the flags of
// `cmp edi, -1` are all that remains). The text cursor x is kept in 0x00822288 (ebx + 2 at the start) and
// every field is drawn at the cursor, which is advanced by a fixed step after each one and handed to the
// text routine 0x0054cbca: the label with string id 0x351 (0x0054d1a2), the number byte +7 (0x0054d969,
// pad character 0x16, no mode bits), +0x44: the lap time dword +0x10 formatted into 0x00823100 by 0x0052ad37
// and drawn with 0x0054d211, +0x78: the time of day (0x0054373b) or, when bit 5 of the flag byte +9 is set,
// the name (0x0054377d), +0x80: the string with id 0x4ce (bit 4), 0x4cf (bit 6) or 0x4d0. The empty routine
// 0x0054d70a is called first. pushal/popal restore every register; the flags are those the last text call
// leaves.
static inline uint32_t AdvanceCursor(uint32_t step) {
    const uint32_t before = GP4_GLOBAL(uint32_t, 0x00822288);
    GP4_GLOBAL(uint32_t, 0x00822288) = before + step;
    return gp4::flags::add32(before, step);
}

static __declspec(noinline) void DrawTime(gp4::Regs& c) { gp4::call_regs(0x0054373b, c); }
static __declspec(noinline) void DrawName(gp4::Regs& c) { gp4::call_regs(0x0054377d, c); }

// FUNCTION: GP4 0x00543682
void __cdecl FUN_00543682(gp4::Regs* r) {
    const uint32_t record = r->edi;
    if (record == 0xffffffffu) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(record, 0xffffffffu));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(record, 0xffffffffu));
    gp4::call_regs(0x0054d70a, c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 2u));
    c.ebx += 2u;
    GP4_GLOBAL(uint32_t, 0x00822288) = c.ebx;
    gp4::call_regs(0x0054cbca, c);

    c.esi = 0x351u;
    gp4::call_regs(0x0054d1a2, c);

    c.eax = GP4_FIELD(uint8_t, record, 7);
    c.ebx = (c.ebx & 0xffff0000u) | 0x16u;
    gp4::call_regs(0x0054d969, c);

    c.eflags = gp4::flags::merge(c.eflags, AdvanceCursor(0x44u));
    c.ebx = GP4_GLOBAL(uint32_t, 0x00822288);
    gp4::call_regs(0x0054cbca, c);

    c.eax = GP4_FIELD(uint32_t, record, 0x10);
    gp4::call_regs(0x0052ad37, c);
    c.edi = record;
    c.esi = 0x00823100u;
    gp4::call_regs(0x0054d211, c);

    c.eflags = gp4::flags::merge(c.eflags, AdvanceCursor(0x78u));
    c.ebx = GP4_GLOBAL(uint32_t, 0x00822288);
    gp4::call_regs(0x0054cbca, c);

    const uint32_t bits = GP4_FIELD(uint8_t, record, 9);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x20u));
    if ((bits & 0x20u) == 0u) {
        DrawTime(c);
    } else {
        DrawName(c);
    }

    c.eflags = gp4::flags::merge(c.eflags, AdvanceCursor(0x80u));
    c.ebx = GP4_GLOBAL(uint32_t, 0x00822288);
    gp4::call_regs(0x0054cbca, c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x10u));
    if ((bits & 0x10u) != 0u) {
        c.esi = 0x4ceu;
    } else {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x40u));
        c.esi = (bits & 0x40u) != 0u ? 0x4cfu : 0x4d0u;
    }
    gp4::call_regs(0x0054d1a2, c);

    r->eflags = c.eflags;
}
GP4_IMPL(0x00543682, FUN_00543682, "regs(ebx:u32, ecx:u32, edi:u32{=0xffffffff,0x830bb4,0x830bd4,0x830bf4,0x830c14,0x830c34}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+script_0052ad37+script_00543682+textout_0054d211+log_004fd730+chanrec_00830bb4+recs_005438a0")
