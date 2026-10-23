#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the text (esi) against the width limit [0x007a8e72]: 0x0054d6f2 is called and the incoming
// eax is stored as the current width [0x007a8e8a]. If eax < limit, the text is drawn at (0, 0)
// (0x0054cb7e, 0x0054d211); otherwise the width is clamped to the limit, the clip box
// (ebp = limit - 1, ecx = [0x007a8e82] - 1) is set by 0x0054cd42, the text drawn, and the clip
// restored by 0x0054cd61. Registers and flags are carried through the callees.
// FUNCTION: GP4 0x00532a67
void __cdecl FUN_00532a67(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    gp4::call_regs(0x0054d6f2, c);
    GP4_GLOBAL(uint32_t, 0x007a8e8a) = c.eax;
    const uint32_t limit = GP4_GLOBAL(uint32_t, 0x007a8e72);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, limit));
    if (c.eax < limit) {
        c.ebx = 0u;
        c.eax = 0u;
        gp4::call_regs(0x0054cb7e, c);
        gp4::call_regs(0x0054d211, c);
    } else {
        c.ebx = 0u;
        c.eax = 0u;
        c.ebp = GP4_GLOBAL(uint32_t, 0x007a8e72);
        GP4_GLOBAL(uint32_t, 0x007a8e8a) = c.ebp;
        c.ecx = GP4_GLOBAL(uint32_t, 0x007a8e82);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.ebp, c.eflags));
        c.ebp = c.ebp - 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.ecx, c.eflags));
        c.ecx = c.ecx - 1u;
        gp4::call_regs(0x0054cd42, c);
        c.ebx = 0u;
        c.eax = 0u;
        gp4::call_regs(0x0054cb7e, c);
        gp4::call_regs(0x0054d211, c);
        gp4::call_regs(0x0054cd61, c);
    }
    *r = c;
}
GP4_IMPL(0x00532a67, FUN_00532a67, "regs(eax:u32[0..8], ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:ptr[0x40]:u8{0x20,0x41,0x42,0}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007a8e72:u32[0..8]}")
