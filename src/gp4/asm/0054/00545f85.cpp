#include <gp4/gp4.h>
#include <gp4/flags.h>

// Big-endian record reader: steps over the tag byte at esi and reads four big-endian 16-bit values
// into ebx, eax, edx and ecx (upper halves zero; ebp = the third, edx), leaving esi past the 8
// value bytes. The flags are those of the final `add esi, 8`.
// FUNCTION: GP4 0x00545f85
static inline uint32_t readBigEndian16(const uint8_t* p) {
    return (static_cast<uint32_t>(p[0]) << 8) | p[1];
}

void __cdecl FUN_00545f85(gp4::Regs* r) {
    const uint32_t cursor = r->esi + 1u;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(cursor));

    r->ebx = readBigEndian16(p);
    r->eax = readBigEndian16(p + 2);
    r->edx = readBigEndian16(p + 4);
    r->ecx = readBigEndian16(p + 6);
    r->ebp = r->edx;
    r->esi = cursor + 8u;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(cursor, 8u));
}
GP4_IMPL(0x00545f85, FUN_00545f85, "regs(esi:ptr[0x40]:bytes) -> (eax, ebx, ecx, edx, esi, ebp, cf, pf, af, zf, sf, of)")
