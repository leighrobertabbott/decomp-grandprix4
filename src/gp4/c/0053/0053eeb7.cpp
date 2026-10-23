#include <gp4/gp4.h>
#include <gp4/flags.h>

// Appends a record to the 16-slot ring of 0x48-byte entries at 0x008300db (counter dword 0x0083055b).
// Hand-written register code between pushal/popal, so every register comes back unchanged and only
// the flags are an output. After `call 0x00541a0a` (a cmp of two globals) a nonzero result (jne) skips
// everything and leaves that cmp's flags. Otherwise, if the counter is 15 or more, the slots 1..15 are
// moved down one slot with a byte copy (the direction flag of the incoming eflags selects the stepping)
// and the counter becomes 14. When bl is nonzero [0x0083059f] takes the counter. The slot
// (counter & 15) gets eax at +0, the 32-bit clock word [0x0081d360] (set by 0x0052acb7) at +4 and the
// control-coded string at esi expanded at +8 (0x0054d7c0, eax = the clock word); then the counter is
// incremented and the flags are those of that `inc`.
// FUNCTION: GP4 0x0053eeb7
void __cdecl FUN_0053eeb7(gp4::Regs* r) {
    gp4::Regs c = *r;
    gp4::call_regs(0x00541a0a, c);
    if ((c.eflags & gp4::flags::ZF) == 0u) {
        r->eflags = gp4::flags::merge(r->eflags, c.eflags);
        return;
    }

    if (GP4_GLOBAL(uint32_t, 0x0083055b) >= 0xfu) {
        GP4_GLOBAL(uint32_t, 0x0083055b) = 0xeu;
        const uint32_t step = ((c.eflags & 0x400u) != 0u) ? 0xffffffffu : 1u;
        uint32_t src = 0x008300dbu + 0x48u;
        uint32_t dst = 0x008300dbu;
        for (uint32_t n = 0u; n != 15u * 0x48u; ++n) {
            GP4_FIELD(uint8_t, dst, 0) = GP4_FIELD(uint8_t, src, 0);
            src += step;
            dst += step;
        }
    }

    const uint32_t counter = GP4_GLOBAL(uint32_t, 0x0083055b);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(r->ebx & 0xffu));
    if ((r->ebx & 0xffu) != 0u) {
        GP4_GLOBAL(uint32_t, 0x0083059f) = counter;
    }
    const uint32_t record = (counter & 0xfu) * 0x48u + 0x008300dbu;
    GP4_FIELD(uint32_t, record, 0) = r->eax;

    gp4::call_regs(0x0052acb7, c);
    const uint32_t clock = GP4_GLOBAL(uint32_t, 0x0081d360);
    GP4_FIELD(uint32_t, record, 4) = clock;

    gp4::Regs s = *r;
    s.eax = clock;
    s.edi = record + 8u;
    s.eflags = c.eflags;
    gp4::call_regs(0x0054d7c0, s);

    const uint32_t before = GP4_GLOBAL(uint32_t, 0x0083055b);
    GP4_GLOBAL(uint32_t, 0x0083055b) = before + 1u;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::inc32(before, s.eflags));
}
GP4_IMPL(0x0053eeb7, FUN_0053eeb7, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:ptr[0x40]:u8{0,0,1,2,3,4,5,0x13,0x14,0x30,0x31,0x41,0x42}, ebp:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=items_0054d7c0; gfields={0x00b1bb40:u32{=0,1}, 0x00ae6b64:u32{=0,1}, 0x0083055b:u32{=0,3,0xe,0xf,0x10,0x12345}, 0x008300db*288/4:u32}")
