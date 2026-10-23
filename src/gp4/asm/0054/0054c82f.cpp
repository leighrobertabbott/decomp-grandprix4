#include <gp4/gp4.h>
#include <gp4/flags.h>

// One round of the start-up CPU timing loop (0x0054c815 calls it 0x61a80 times between two timer reads):
// a fixed mix of instructions whose results are only kept in registers. imul/idiv/mul/div by 0x2345 on
// 0x1234 round-trip back to 0x1234 with edx = 0. The dword at 0x00822300 and the byte at 0x00822301 are
// loaded and stored back through eax and ebx at dword, word and byte width (no change in memory); the
// partial loads leave eax = ebx = (dword & ~0xff) | byte[+1]. add/sub/or/cmp on eax, ebx, edx and on
// esi/edi follow: only `or esi, edi` changes a register (esi |= edi). The empty pushal/popal routine
// 0x0054c8ca is called, then ecx counts 8 down to 0. The flags are those of the final `dec ecx`
// (1 -> 0) with CF kept from the last `cmp si, di`.
// FUNCTION: GP4 0x0054c82f
void __cdecl FUN_0054c82f(gp4::Regs* r) {
    int32_t remainder = 0;
    const int64_t product = static_cast<int64_t>(0x1234) * static_cast<int64_t>(0x2345);
    const int32_t quotient = gp4::idiv64(product, 0x2345, &remainder);
    const uint64_t product2 = static_cast<uint64_t>(static_cast<uint32_t>(quotient)) * 0x2345u;
    uint32_t remainder2 = 0;
    const uint32_t quotient2 = gp4::div64(product2, 0x2345u, &remainder2);
    (void)quotient2;
    const uint32_t edx = remainder2;

    const uint32_t dword = GP4_GLOBAL(uint32_t, 0x00822300);
    const uint32_t byteAt1 = GP4_GLOBAL(uint8_t, 0x00822301);
    const uint32_t partial = (dword & 0xffffff00u) | byteAt1;
    const uint32_t eax = partial | edx;

    const uint32_t edi = r->edi;
    const uint32_t esi = r->esi | edi;
    const uint32_t arith = gp4::flags::sub16(esi & 0xffffu, edi & 0xffffu);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eax = eax;
    c.ebx = partial;
    c.edx = edx;
    c.esi = esi;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    gp4::call_regs(0x0054c8ca, c);

    r->eax = eax;
    r->ebx = partial;
    r->ecx = 0u;
    r->edx = edx;
    r->esi = esi;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::dec32(1u, c.eflags));
}
GP4_IMPL(0x0054c82f, FUN_0054c82f, "regs(edi:u32, esi:u32) -> (eax, ebx, ecx, edx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32")
