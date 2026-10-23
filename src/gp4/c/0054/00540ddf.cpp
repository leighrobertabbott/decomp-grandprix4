#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal wrapper that refreshes the menu item chains (the sibling of 0x00540e3a): runs every item handler
// (0x0053cb41), then picks the item flag mask in ebx: 0x3b when the byte [0x007ab020] is clear; otherwise the
// slot of this machine's id [0x00b1bb40] is looked up (0x00541d06) and a slot whose kind byte (+0x14) is 1
// gives 0x18f, anything else 0. When this machine's id differs from the host id (0x00541a0a, flags of its
// `cmp`) the mask gets 0x188 or-ed in. The item chain 0x00848e04 is then walked with that mask (0x0053e4db,
// eax = mask), followed by the mode/player item pick 0x00540f61 and the selection update 0x00541059. popal
// restores every register; the flags are those of the last flag writer, i.e. the ones the last callee leaves.
// FUNCTION: GP4 0x00540ddf
void __cdecl FUN_00540ddf(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0053cb41, c);
    c.ebx = 0u;
    const uint8_t gate = GP4_GLOBAL(uint8_t, 0x007ab020);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(gate, 0u));
    if (gate == 0u) {
        c.ebx = 0x3bu;
    } else {
        c.eax = GP4_GLOBAL(uint32_t, 0x00b1bb40);
        gp4::call_regs(0x00541d06, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        if (c.eax != 0u) {
            const uint8_t kind = GP4_FIELD(uint8_t, c.eax, 0x14);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(kind, 1u));
            if (kind == 1u) {
                c.ebx = 0x18fu;
            }
        }
    }
    gp4::call_regs(0x00541a0a, c);
    if ((c.eflags & gp4::flags::ZF) == 0u) {
        c.ebx |= 0x188u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.ebx));
    }
    c.esi = 0x00848e04u;
    c.eax = c.ebx;
    gp4::call_regs(0x0053e4db, c);
    gp4::call_regs(0x00540f61, c);
    gp4::call_regs(0x00541059, c);

    // popal: every register comes back, the flags stay.
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00540ddf, FUN_00540ddf, "regs() -> (cf, pf, af, zf, sf, of); globals=layout=menu_0084300a+slots_00541d5a+full_00541a18+kind_00541cdb+host_00b1bb40+items_0053dc57+sel_0053ccc7+sel_0053d8c5; gfields={0x007ab020:u8{=0,1,2}}")
