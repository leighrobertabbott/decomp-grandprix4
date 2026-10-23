#include <gp4/gp4.h>
#include <gp4/flags.h>

// Keyword matcher: eax points at a table of {name ptr, value} pairs ended by a zero name pointer, esi at the
// token. Each name is compared with `repe cmpsb` (at most 0xff bytes); it matches when the first mismatch
// (or the 255th byte) falls on the name's NUL and the token byte there is <= 0x20. A match leaves esi on that
// token byte, eax on the entry and CF clear; a miss restarts from the token at the next entry, and running off
// the table leaves esi at the token start, eax on the terminating entry and CF set. ebx, ecx and edi are kept.
// FUNCTION: GP4 0x0054c4d3
void __cdecl FUN_0054c4d3(gp4::Regs* r) {
    const uint32_t start = r->esi;
    uint32_t entry = r->eax;
    for (;;) {
        const uint8_t* name = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(
            GP4_FIELD(uint32_t, reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(entry)), 0)));
        const uint8_t* token = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(start));
        uint32_t count = 0xffu;
        uint8_t a;
        uint8_t b;
        do {
            a = *token;
            b = *name;
            ++token;
            ++name;
            --count;
        } while (a == b && count != 0u);
        if (name[-1] == 0u && token[-1] <= 0x20u) {
            const uint32_t after = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(token));
            r->eax = entry;
            r->esi = after - 1u;
            r->eflags = gp4::flags::merge(r->eflags, gp4::flags::dec32(after, 0u) & ~gp4::flags::CF);
            return;
        }
        entry += 8u;
        const uint32_t next = GP4_FIELD(uint32_t, reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(entry)), 0);
        if (next == 0u) {
            r->eax = entry;
            r->esi = start;
            r->eflags = gp4::flags::merge(r->eflags, (gp4::flags::sub32(next, 0u) & ~gp4::flags::CF) | gp4::flags::CF);
            return;
        }
    }
}
GP4_IMPL(0x0054c4d3, FUN_0054c4d3, "regs(eax:u32{=0x833a2c}, esi:ptr[0x40]:layout=kw_0054c4c3) -> (eax, esi, cf, pf, af, zf, sf, of)")
