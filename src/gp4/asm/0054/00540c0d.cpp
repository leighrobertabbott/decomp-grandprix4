#include <gp4/gp4.h>
#include <gp4/flags.h>

// Message handler of the six static device-slot items (esi = the item; edx = the message, 0 is returned in
// edx). The item's dword +0x26 selects one of the 0x34-byte device slots at 0x00ae6b68 (its first four
// dwords are a GUID) and its dword +0xe points at the cell that holds the selected GUID.
//   1: clears flag bit 7 of the byte +0x1f; when the cell is not all zero and equals the slot's GUID
//      (`repe cmpsd` over four dwords) the bit is set again. eax = the cell's OR, or the slot address;
//      edi = the cell pointer.
//   2: when the slot's GUID is not all zero it is copied into the cell (4 x movsd), then the selection
//      refresh 0x00540be6 runs. eax = the slot address, ebx = the OR of the slot's GUID.
//   5, 6: clears the dword 0x0082fd88.
// pushal/popal restore every register around the compare and the copy; the flags are those of the last
// flag writer on the path taken.
static inline uint32_t SlotAddress(uint32_t item) {
    return GP4_FIELD(uint32_t, item, 0x26) * 0x34u + 0x00ae6b68u;
}

// FUNCTION: GP4 0x00540c0d
void __cdecl FUN_00540c0d(gp4::Regs* r) {
    const uint32_t command = r->edx;
    const uint32_t item = r->esi;
    uint32_t flags;

    if (command == 1u) {
        GP4_FIELD(uint8_t, item, 0x1f) = static_cast<uint8_t>(GP4_FIELD(uint8_t, item, 0x1f) & 0x7fu);
        const uint32_t cell = GP4_FIELD(uint32_t, item, 0xe);
        const uint32_t* cellWords = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(cell));
        r->edi = cell;
        uint32_t any = cellWords[0];
        any |= cellWords[1];
        any |= cellWords[2];
        any |= cellWords[3];
        r->eax = any;
        flags = gp4::flags::logic32(any);
        if (any != 0u) {
            const uint32_t slot = SlotAddress(item);
            const uint32_t* slotWords = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(slot));
            r->eax = slot;
            bool equal = true;
            for (uint32_t k = 0u; k != 4u; ++k) {
                flags = gp4::flags::sub32(slotWords[k], cellWords[k]);
                if (slotWords[k] != cellWords[k]) {
                    equal = false;
                    break;
                }
            }
            if (equal) {
                const uint8_t updated = static_cast<uint8_t>(GP4_FIELD(uint8_t, item, 0x1f) | 0x80u);
                GP4_FIELD(uint8_t, item, 0x1f) = updated;
                flags = gp4::flags::logic8(updated);
            }
        }
    } else if (command == 2u) {
        const uint32_t slot = SlotAddress(item);
        const uint32_t* slotWords = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(slot));
        r->eax = slot;
        uint32_t any = slotWords[0];
        any |= slotWords[1];
        any |= slotWords[2];
        any |= slotWords[3];
        r->ebx = any;
        flags = gp4::flags::logic32(any);
        if (any != 0u) {
            const uint32_t cell = GP4_FIELD(uint32_t, item, 0xe);
            uint32_t* cellWords = reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(cell));
            r->edi = cell;
            for (uint32_t k = 0u; k != 4u; ++k) {
                cellWords[k] = slotWords[k];
            }
        }
        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.st_xin_mask = 0;
        c.st_xout_mask = 0;
        c.eflags = gp4::flags::merge(c.eflags, flags);
        gp4::call_regs(0x00540be6, c);
        flags = c.eflags;
    } else if (command == 5u) {
        GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        flags = gp4::flags::sub32(command, 5u);
    } else {
        flags = gp4::flags::sub32(command, 6u);
        if (command == 6u) {
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        }
    }

    r->edx = 0u;
    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x00540c0d, FUN_00540c0d, "regs(edx:u32{=0,1,1,1,1,2,2,2,3,4,5,6,7,0xffffffff}, esi:u32{=0x848cf0,0x848d1a,0x848d44,0x848d6e,0x848d98,0x848dc2}, edi:u32) -> (eax, ebx, edx, edi, cf, pf, af, zf, sf, of); globals=layout=cells_00540be6+dev_00540c0d")
