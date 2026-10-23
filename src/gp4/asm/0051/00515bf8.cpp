#include <gp4/gp4.h>
#include <gp4/flags.h>

// Event handler (entry 0x00817280 of the handler table): the low nibble of eax is looked up in the nine-byte
// table at 0x0088ff47; a miss returns at once with eax = 9, ecx = the nibble and the flags of `cmp eax, 9`.
// A hit at index i updates one bit of the mask dword [0x00866134]: the target slot is i + 9 when the bit
// `nibble` of the word [0x007ad892] is set, else i, and the slot is only reached when the bit `nibble` of
// [0x00679b5a] is set (nibble 5 with the car record [0x0066d820] whose byte +0xe6 has bit 3 clear forces
// slot 0x10; esi is loaded with the record pointer whenever the nibble is 5). Slots below 9 are cleared
// with `and mask, ~(1 << slot)` where `not ax` only inverts the low word, so the AND also clears the upper
// half of the dword; slots from 9 are set (1 << (slot - 9)). When the second bit is clear only the clearing
// of slot i is done (the original's `sub eax, 9` is dead there: i < 9). It then calls the overlay gate
// 0x0051d1d0 with ebp = ebx = 0 and edx = i and stores 0xff in the byte 0x00954169. The slot update sits
// between pushal and popal; the flags are those the gate leaves.
// FUNCTION: GP4 0x00515bf8
void __cdecl FUN_00515bf8(gp4::Regs* r) {
    const uint32_t key = r->eax & 0xfu;
    const uint8_t* table = GP4_ARRAY(const uint8_t, 0x0088ff47);

    uint32_t index = 0u;
    for (;;) {
        if (key == table[index]) {
            break;
        }
        index += 1u;
        if (index == 9u) {
            r->eax = 9u;
            r->ecx = key;
            r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(9u, 9u));
            return;
        }
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.ecx = key;
    c.eax = index;

    bool forced = false;
    if (key == 5u) {
        c.esi = GP4_GLOBAL(uint32_t, 0x0066d820);
        if (c.esi != 0u) {
            gp4::call_regs(0x004080d1, c);
            if ((c.eflags & gp4::flags::CF) != 0u) {
                forced = true;
            }
        }
    }

    uint32_t slot = 0u;
    bool update = true;
    if (forced) {
        slot = 0x10u;
        c.eax = slot;
    } else {
        const uint32_t offset = ((GP4_GLOBAL(uint16_t, 0x007ad892) >> key) & 1u) != 0u ? 9u : 0u;
        c.ebx = offset;
        if (((GP4_GLOBAL(uint16_t, 0x00679b5a) >> key) & 1u) != 0u) {
            slot = index + offset;
            c.eax = slot;
        } else {
            update = false;
            uint32_t shift = index;
            if (static_cast<int32_t>(index) >= 9) {
                shift = index - 9u;
            }
            c.ecx = shift;
            const uint32_t bit = 1u << (shift & 31u);
            c.eax = (bit & 0xffff0000u) | (~bit & 0xffffu);
            GP4_GLOBAL(uint32_t, 0x00866134) &= c.eax;
        }
    }
    if (update) {
        if (static_cast<int32_t>(slot) < 9) {
            const uint32_t bit = 1u << (slot & 31u);
            GP4_GLOBAL(uint32_t, 0x00866134) &= (bit & 0xffff0000u) | (~bit & 0xffffu);
        } else {
            GP4_GLOBAL(uint32_t, 0x00866134) |= 1u << ((slot - 9u) & 31u);
        }
    }

    c.edx = index;
    c.ebx = 0u;
    c.ebp = 0u;
    gp4::call_regs(0x0051d1d0, c);
    GP4_GLOBAL(uint8_t, 0x00954169) = 0xffu;

    r->eax = c.eax;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->ebx = c.ebx;
    r->esi = c.esi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00515bf8, FUN_00515bf8, "regs(eax:u32{=0,1,2,3,4,5,5,5,6,7,8,9,0x15,0x35,0xf}) -> (eax, ecx, edx, ebx, esi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=gfx_0051d1df; gfields={0x0088ff47*9/1:u8{=0,1,2,3,4,5,5,6,7,8,9,10,15}, 0x0066d820:nptr[0xee]:bytes, 0x007ad892:u16, 0x00679b5a:u16}")
