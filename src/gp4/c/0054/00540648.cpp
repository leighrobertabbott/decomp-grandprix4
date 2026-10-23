#include <gp4/gp4.h>
#include <gp4/flags.h>

// Multiplayer driver-key refresh (pushal/popal wrapper). Only in the menu mode [0x007ab020] == 1: the slot of the
// player id [0x00b1bb40] is looked up (0x00541d06, eax = 0 when there is none) and turned into its slot index
// (0x00541d44, low byte = the key). Each of the 22 driver option bytes at 0x007c2a48 loses its bits 6 and 7, then,
// when the matching key byte of 0x007c2a1c is not 0xff, gets bit 7 (the key equals the slot index) or bits 6 and 7
// (another slot's key). 0x0052d20d then rebuilds the menu. popal restores every register; the flags are those of
// the first compare (mode != 1), of `or eax, eax` (no slot), or the ones 0x0052d20d leaves.
// FUNCTION: GP4 0x00540648
void __cdecl FUN_00540648(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007ab020);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 1u));
    if (mode == 1u) {
        c.eax = GP4_GLOBAL(uint32_t, 0x00b1bb40);
        gp4::call_regs(0x00541d06, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        if (c.eax != 0u) {
            gp4::call_regs(0x00541d44, c);
            const uint8_t slotIndex = static_cast<uint8_t>(c.eax);
            const uint8_t* const keys = GP4_ARRAY(uint8_t, 0x007c2a1c);
            uint8_t* const options = GP4_ARRAY(uint8_t, 0x007c2a48);
            for (uint32_t i = 0u; i < 0x16u; ++i) {
                options[i] = static_cast<uint8_t>(options[i] & 0x3fu);
                if (keys[i] != 0xffu) {
                    if (keys[i] == slotIndex) {
                        options[i] = static_cast<uint8_t>(options[i] | 0x80u);
                    } else {
                        options[i] = static_cast<uint8_t>(options[i] | 0xc0u);
                    }
                }
            }
            gp4::call_regs(0x0052d20d, c);
        }
    }
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00540648, FUN_00540648, "regs() -> (cf, pf, af, zf, sf, of); globals=layout=slots_00541d5a+kind_00541cdb+slotsel_00540884+host_00b1bb40+keys_0052848b+frames_008174f8+mode_007aafd3+cell_0053ae38+menu_0052d57f; gfields={0x007ab020:u8{0,1,1,1}, 0x0082fffd:u8{=0}, 0x0082fd5e:u8{=0}, 0x007ab1a0:u8{0xff,0,1}, 0x00823690:u32[0..21], 0x007c2a48*44/1:u8, 0x007c2a74*44/1:u8{0,1,1,1,2}, 0x007c2a1c*22/1:u8{0xff,0xff,0,1,2,3}}")
