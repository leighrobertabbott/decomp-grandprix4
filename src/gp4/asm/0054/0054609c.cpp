#include <gp4/gp4.h>
#include <gp4/flags.h>

// Big-endian word as read by `movzx r, word [esi]` followed by `xchg` of the byte halves.
static inline uint32_t swapped(uint32_t address) {
    const uint32_t word = GP4_GLOBAL(uint16_t, address);
    return ((word & 0xffu) << 8) | (word >> 8);
}

// Text-script opcode handler: steps esi past the opcode byte, reads two big-endian words (ebx = first,
// eax = second) and passes them to the stdcall routine 0x00546293 (first word pushed last, so it is the
// first argument: it scales them by the 0xb1bf40/0xb1bf80 factors into 0x00831560/0x00831564), then
// moves esi four bytes on. The callee preserves eax/ebx/edx; the flags are those of the final `add esi, 4`.
// FUNCTION: GP4 0x0054609c
void __cdecl FUN_0054609c(gp4::Regs* r) {
    const uint32_t cursor = r->esi + 1u;
    const uint32_t first = swapped(cursor);
    const uint32_t second = swapped(cursor + 2u);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.esi = cursor;
    c.ebx = first;
    c.eax = second;
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::inc32(r->esi, r->eflags));
    const uint32_t args[2] = {first, second};
    gp4::call_regs_stdcall(0x00546293, c, args);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = cursor + 4u;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(cursor, 4u));
}
GP4_IMPL(0x0054609c, FUN_0054609c, "regs(esi:ptr[0x40]:bytes) -> (eax, ebx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32")
