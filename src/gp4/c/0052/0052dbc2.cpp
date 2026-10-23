#include <gp4/gp4.h>
#include <gp4/flags.h>

// Key-binding lookup (tail of the wrapper 0x0052dbbc). The routine saves ebx/ecx/edx and pops a key word
// with 0x0052d729 (eax, CF set = the high byte of the word is zero). A word of class 0x400
// (eax & 0x600 == 0x400) is masked with 0x21ff and looked up first in the 0xc-byte binding table at
// 0x0052de19 ({type, enabled, ..., word pointer at +4}, type 0 ends it; entries of type 1 that are enabled
// are compared by the masked word their pointer addresses) and then in the zero-terminated word list at
// 0x008246f6. A table hit writes the key description into 0x00823300 with the text interpreter 0x0054d798
// (ids 0x435..0x438) and the key-name builder 0x0052dda1, shows the record 0x008246e2 with 0x0053c8c8, drains
// the key queue (0x0052d752) and clears the wanted-key bitmap (0x0052d6d8) inside a pushal/popal pair (only the
// flags escape it). A list hit drains the queue and clears the bitmap. Either hit, and every early exit,
// leaves with `stc`; a miss leaves with `clc` and the masked word. Only eax and the flags come back: ebx,
// ecx, edx are popped and the rest is untouched or restored by popal.
static inline void finish(gp4::Regs* r, uint32_t eax, uint32_t flags, bool carry) {
    flags = carry ? (flags | gp4::flags::CF) : (flags & ~gp4::flags::CF);
    r->eax = eax;
    r->eflags = gp4::flags::merge(r->eflags, flags);
}

// FUNCTION: GP4 0x0052dbc2
void __cdecl FUN_0052dbc2(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0052d729, c);
    if ((c.eflags & gp4::flags::CF) != 0u) {
        finish(r, c.eax, c.eflags, true);
        return;
    }

    const uint32_t cls = c.eax & 0x600u;
    if (cls != 0x400u) {
        finish(r, c.eax, gp4::flags::sub32(cls, 0x400u), true);
        return;
    }
    const uint32_t key = c.eax & 0x21ffu;
    c.eax = key;

    uint32_t entry = 0x0052de19u;
    while (GP4_GLOBAL(uint8_t, entry) != 0u) {
        if (GP4_GLOBAL(uint8_t, entry) == 1u && GP4_FIELD(uint8_t, entry, 1) != 0u) {
            const uint32_t word = GP4_FIELD(uint32_t, entry, 4);
            const uint32_t masked = GP4_FIELD(uint16_t, word, 0) & 0x21ffu;
            if (key == masked) {
                // Match: pushal ... popal around the text output.
                c.ebx = word;
                c.ecx = (c.ecx & 0xffff0000u) | masked;
                c.edx = entry;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(key, masked));
                c.edi = 0x00823300u;
                c.esi = 0x435u;
                gp4::call_regs(0x0054d798, c);
                gp4::call_regs(0x0052dda1, c);
                c.esi = 0x436u;
                gp4::call_regs(0x0054d798, c);
                const uint32_t plain = GP4_FIELD(uint16_t, c.ebx, 0) & 0xe1ffu;
                c.ecx = (c.ecx & 0xffff0000u) | plain;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(c.eax & 0xffffu, plain));
                if ((c.eax & 0xffffu) == plain) {
                    c.esi = 0x437u;
                    gp4::call_regs(0x0054d798, c);
                } else {
                    c.eax = GP4_FIELD(uint16_t, c.ebx, 0);
                    gp4::call_regs(0x0052dda1, c);
                }
                c.esi = 0x438u;
                gp4::call_regs(0x0054d798, c);
                c.esi = 0x008246e2u;
                gp4::call_regs(0x0053c8c8, c);
                gp4::call_regs(0x0052d752, c);
                gp4::call_regs(0x0052d6d8, c);
                finish(r, key, c.eflags, true);
                return;
            }
        }
        entry += 0xc;
    }

    uint32_t list = 0x008246f6u;
    for (;;) {
        const uint32_t masked = GP4_FIELD(uint16_t, list, 0) & 0x21ffu;
        if (key == masked) {
            c.ebx = list;
            c.ecx = (c.ecx & 0xffff0000u) | masked;
            c.edx = entry;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(key, masked));
            gp4::call_regs(0x0052d752, c);
            gp4::call_regs(0x0052d6d8, c);
            finish(r, c.eax, c.eflags, true);
            return;
        }
        list += 2u;
        const uint32_t next = GP4_FIELD(uint16_t, list, 0);
        if (next == 0u) {
            finish(r, key, gp4::flags::sub16(next, 0u), false);
            return;
        }
    }
}
GP4_IMPL(0x0052dbc2, FUN_0052dbc2, "regs(eax:u32) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=keyq_008245c0+script_0054d798+keybindm_0052dbc2")
