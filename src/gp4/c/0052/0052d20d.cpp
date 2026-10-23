#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu node chain rooted at the cell 0x0083e782 (link at node +0). Eight hops reach the first of six consecutive
// nodes whose flag byte (+0x1f) gets bit 0x10; the second node pair of the 2-step walk below is reached by
// following three links from the previous one.
static inline uint32_t LoadLink(uint32_t node) {
    return GP4_FIELD(uint32_t, node, 0);
}

static inline void SetFlagBits(uint32_t node, uint32_t bits) {
    GP4_FIELD(uint8_t, node, 0x1f) = static_cast<uint8_t>(GP4_FIELD(uint8_t, node, 0x1f) | bits);
}

static inline void ClearFlagBits(uint32_t node, uint32_t keep) {
    GP4_FIELD(uint8_t, node, 0x1f) = static_cast<uint8_t>(GP4_FIELD(uint8_t, node, 0x1f) & keep);
}

// Rebuilds the cursor items of the driver-option menu (pushal/popal wrapper): the cursor object is refreshed
// (0x005284fc), the colour index tables are refilled from [0x823690] (0x0052d51c), the six items from the 8th node
// of the chain get bit 0x10, and for the two driver slots esi = [0x823690] * 2 + 0 / 1 whose state byte
// [0x7c2a74 + esi] is 1 the three nodes of each step point (+0xe) at the option byte [0x7c2a48 + esi], their
// bits 0x30 are cleared, 0x0052d57f resets the cursors and bits 0x20 / 0x80 are set from the option byte (menu mode
// byte [0x7ab020], else [0x7aafd3] == 0xff and [0x7ab1a0]); the name pointer (+0xe of the first node) is
// 0x7c2b3c + ((option & 0x3f) - 1) * 0x18. popal restores every register; the flags are those of the loop's
// final `dec ecx` (CF kept from the last compare / add of the second step), then 0x0052d30a leaves them.
// FUNCTION: GP4 0x0052d20d
void __cdecl FUN_0052d20d(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x005284fc, c);
    gp4::call_regs(0x0052d51c, c);

    uint32_t node = 0x0083e782u;
    for (int hop = 0; hop < 8; ++hop) {
        node = LoadLink(node);
    }
    const uint32_t first = node;
    for (int n = 0; n < 6; ++n) {
        SetFlagBits(node, 0x10u);
        node = LoadLink(node);
    }

    node = first;
    uint32_t slot = GP4_GLOBAL(uint32_t, 0x00823690) << 1;
    uint32_t flags = 0u;
    for (int step = 0; step < 2; ++step, ++slot) {
        const uint32_t second = LoadLink(node);
        const uint32_t third = LoadLink(second);
        const uint8_t used = GP4_ARRAY(uint8_t, 0x007c2a74)[slot];
        flags = gp4::flags::sub8(used, 1u);
        if (used == 1u) {
            const uint32_t nameIndex = (GP4_ARRAY(uint8_t, 0x007c2a48)[slot] & 0x3fu) - 1u;
            ClearFlagBits(node, 0xcfu);
            ClearFlagBits(second, 0xcfu);
            ClearFlagBits(third, 0xcfu);
            const uint32_t cell = slot + 0x007c2a48u;
            GP4_FIELD(uint32_t, second, 0xe) = cell;
            GP4_FIELD(uint32_t, third, 0xe) = cell;
            gp4::call_regs(0x0052d57f, c);
            if (GP4_GLOBAL(uint8_t, 0x007ab020) != 0u) {
                if ((GP4_ARRAY(uint8_t, 0x007c2a48)[slot] & 0xc0u) == 0xc0u) {
                    SetFlagBits(node, 0x20u);
                    SetFlagBits(second, 0x20u);
                    SetFlagBits(third, 0x20u);
                }
                ClearFlagBits(second, 0x7fu);
                ClearFlagBits(third, 0x7fu);
                if ((GP4_ARRAY(uint8_t, 0x007c2a48)[slot] & 0x80u) != 0u) {
                    SetFlagBits(second, 0x80u);
                    SetFlagBits(third, 0x80u);
                }
            } else if (GP4_GLOBAL(uint8_t, 0x007aafd3) == 0xffu) {
                uint32_t wanted = 0xc0u;
                if (GP4_GLOBAL(uint8_t, 0x007ab1a0) != 0xffu) {
                    wanted = 0x80u;
                }
                if ((GP4_ARRAY(uint8_t, 0x007c2a48)[slot] & 0xc0u) == wanted) {
                    SetFlagBits(node, 0x20u);
                    SetFlagBits(second, 0x20u);
                    SetFlagBits(third, 0x20u);
                }
            }
            const uint32_t name = nameIndex * 0x18u;
            flags = gp4::flags::add32(name, 0x007c2b3cu);
            GP4_FIELD(uint32_t, node, 0xe) = name + 0x007c2b3cu;
        }
        node = LoadLink(LoadLink(LoadLink(node)));
    }

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(1u, flags));
    gp4::call_regs(0x0052d30a, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052d20d, FUN_0052d20d, "regs() -> (cf, pf, af, zf, sf, of); globals=layout=keys_0052848b+frames_008174f8+mode_007aafd3+flag_007ab020+cell_0053ae38+menu_0052d57f; gfields={0x0082fd5e:u8{=0}, 0x007ab1a0:u8{0xff,0,1}, 0x00823690:u32[0..21], 0x007c2a48*44/1:u8, 0x007c2a74*44/1:u8{0,1,1,1,2}}")
