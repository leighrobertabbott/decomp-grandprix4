#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item value handler selected by the event in edx (esi = the item, ebx = its value cell, the stored
// value is the dword +0x26 of the item):
//   1     clear bit 7 of the item flags (+0x1f), compare the cell with the dword +0x26 (0x005398c4) and
//         set bit 7 again when equal;
//   5, 6  run 0x0053f087 (pushal/popal) and clear bit 7 of the item flags.
// The second `cmp edx, 5 / cmp edx, 6` pair that clears [0x0082fd88] can never be reached (5 and 6 were
// taken by the first pair); the compiler would fold it away, so the test sits in a helper.
// edx comes back 0; the flags are those of the last writer on the path.
static __declspec(noinline) bool IsEvent5Or6(uint32_t event) { return event == 5u || event == 6u; }

// FUNCTION: GP4 0x0053ef65
void __cdecl FUN_0053ef65(gp4::Regs* r) {
    const uint32_t event = r->edx;
    const uint32_t item = r->esi;
    uint32_t arith;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    if (event == 1u) {
        GP4_FIELD(uint8_t, item, 0x1f) = static_cast<uint8_t>(GP4_FIELD(uint8_t, item, 0x1f) & 0x7fu);
        c.eax = GP4_FIELD(uint32_t, item, 0x26);
        gp4::call_regs(0x005398c4, c);
        arith = c.eflags;
        if ((c.eflags & gp4::flags::ZF) != 0u) {
            const uint8_t marked = static_cast<uint8_t>(GP4_FIELD(uint8_t, item, 0x1f) | 0x80u);
            GP4_FIELD(uint8_t, item, 0x1f) = marked;
            arith = gp4::flags::logic8(marked);
        }
    } else if (event == 5u || event == 6u) {
        gp4::call_regs(0x0053f087, c);
        const uint8_t cleared = static_cast<uint8_t>(GP4_FIELD(uint8_t, item, 0x1f) & 0x7fu);
        GP4_FIELD(uint8_t, item, 0x1f) = cleared;
        arith = gp4::flags::logic8(cleared);
    } else {
        arith = gp4::flags::sub32(event, 6u);
        if (IsEvent5Or6(event)) {
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        }
    }

    c.edx = 0u;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    *r = c;
}
GP4_IMPL(0x0053ef65, FUN_0053ef65, "regs(eax:u32, edx:u32{1,5,6,0,1,5,6}, ebx:ptr[8]:layout=cell_005292c0, esi:ptr[0x40]:layout=item_00529148) -> (eax, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32")
