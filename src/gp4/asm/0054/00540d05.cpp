#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item event handler: edx is the event, esi the item (flag byte at +0x1f, id dword at +0x26).
//   1   clear bit 7 of the flag byte, then look up the slot of this machine's id [0x00b1bb40] (0x00541d06); a slot
//       whose byte +0x14 equals the item id sets bit 7 again.
//   2   first send the item id to 0x005402cc, set bit 6 of the flag byte and the three marker bytes
//       0x0081e4fb / 0x0081e4fe / 0x0082fd5f to 0xff, then do the same as for 1.
//   5/6 clear the dword 0x0082fd88.
// edx is 0 afterwards on every path; the flags are those of the last compare / logic operation.
static __declspec(noinline) void CheckSlot(gp4::Regs& c, uint32_t item) {
    const uint32_t cleared = GP4_FIELD(uint8_t, item, 0x1f) & 0x7fu;
    GP4_FIELD(uint8_t, item, 0x1f) = static_cast<uint8_t>(cleared);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(cleared));

    c.eax = GP4_GLOBAL(uint32_t, 0x00b1bb40);
    gp4::call_regs(0x00541d06, c);
    const uint32_t slot = c.eax;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(slot));
    if (slot == 0u) {
        return;
    }
    const uint32_t wanted = GP4_FIELD(uint8_t, slot, 0x14);
    c.eax = wanted;
    const uint32_t id = GP4_FIELD(uint32_t, item, 0x26);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(wanted, id));
    if (wanted != id) {
        return;
    }
    const uint32_t marked = GP4_FIELD(uint8_t, item, 0x1f) | 0x80u;
    GP4_FIELD(uint8_t, item, 0x1f) = static_cast<uint8_t>(marked);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(marked));
}

// FUNCTION: GP4 0x00540d05
void __cdecl FUN_00540d05(gp4::Regs* r) {
    const uint32_t event = r->edx;
    const uint32_t item = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    if (event == 1u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(event, 1u));
        CheckSlot(c, item);
    } else if (event == 2u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(event, 2u));
        c.eax = GP4_FIELD(uint32_t, item, 0x26);
        gp4::call_regs(0x005402cc, c);
        const uint32_t marked = GP4_FIELD(uint8_t, item, 0x1f) | 0x40u;
        GP4_FIELD(uint8_t, item, 0x1f) = static_cast<uint8_t>(marked);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(marked));
        GP4_GLOBAL(uint8_t, 0x0081e4fb) = 0xff;
        GP4_GLOBAL(uint8_t, 0x0081e4fe) = 0xff;
        GP4_GLOBAL(uint8_t, 0x0082fd5f) = 0xff;
        CheckSlot(c, item);
    } else if (event == 5u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(event, 5u));
        GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
    } else {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(event, 6u));
        if (event == 6u) {
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        }
    }

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = 0u;
    r->eflags = c.eflags;
}
GP4_IMPL(0x00540d05, FUN_00540d05, "regs(eax:u32, edx:u32{=0,1,2,3,5,6,0x80000000}, esi:ptr[0x40]:{0x1f:u8, 0x26:u32{=0,1,2,3}}) -> (eax, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a+kind_00541cdb+slotsel_00540884+host_00b1bb40; gfields={0x007ab014:u32, 0x0081e5bc:u32, 0x00b1b8ec*22/0x1c:u8{=0,1,2,3}}")
