#include <gp4/gp4.h>
#include <gp4/flags.h>

// Picks the text slot for the front-end menu (12 slots of 0x40 bytes at 0x007ab1a4, index byte
// 0x007ab4a4). If the current slot is in use (byte +0x00 or +0x20 nonzero) the first free slot is
// looked up with 0x0053f3f8 (eax = index, 12 when all are used) and becomes the current one; an eax of -1
// would leave at once (never happens). The slot address is stored in [0x0082ff34], and the +0xe text
// pointers of the third and fourth items of the menu list rooted at 0x008483ba (links followed with
// `mov esi,[esi]`) are pointed at the slot (+0x00) and slot + 0x20. The menu is then run
// (esi = the root cell) with 0x0053c8af, whose result (>= 2 counts as 1) selects an entry of the
// `jmp [eax]` table at 0x0053f1f4: entry 0 returns, entry 1 clears bytes +0x00 and +0x20 of the slot.
// eax ends as 0x0053f1f4 + 4 * min(result, 1), or as the slot address for entry 1.
// FUNCTION: GP4 0x0053f178
void __cdecl FUN_0053f178(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    uint32_t slot = static_cast<uint32_t>(GP4_GLOBAL(uint8_t, 0x007ab4a4)) * 0x40u + 0x007ab1a4u;
    if (GP4_FIELD(uint8_t, slot, 0) != 0u || GP4_FIELD(uint8_t, slot, 0x20) != 0u) {
        c.eax = slot;
        gp4::call_regs(0x0053f3f8, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xffffffffu));
        if (c.eax == 0xffffffffu) {
            *r = c;
            return;
        }
        GP4_GLOBAL(uint8_t, 0x007ab4a4) = static_cast<uint8_t>(c.eax);
        slot = c.eax * 0x40u + 0x007ab1a4u;
    }
    GP4_GLOBAL(uint32_t, 0x0082ff34) = slot;

    uint32_t node = 0x008483bau;
    for (uint32_t n = 3; n != 0; --n) {
        node = GP4_FIELD(uint32_t, node, 0);
    }
    GP4_FIELD(uint32_t, node, 0xe) = slot;
    node = GP4_FIELD(uint32_t, node, 0);
    GP4_FIELD(uint32_t, node, 0xe) = slot + 0x20u;

    c.eax = slot;
    c.ebx = slot + 0x20u;
    c.ecx = 0u;
    c.esi = 0x008483bau;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(slot, 0x20u));
    gp4::call_regs(0x0053c8af, c);

    uint32_t index = c.eax;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(index, 2u));
    if (index >= 2u) {
        index = 1u;
    }
    index <<= 2;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(index, 0x0053f1f4u));
    c.eax = index + 0x0053f1f4u;
    if (index != 0u) {
        c.eax = GP4_GLOBAL(uint32_t, 0x0082ff34);
        GP4_FIELD(uint8_t, c.eax, 0) = 0u;
        GP4_FIELD(uint8_t, c.eax, 0x20) = 0u;
    }
    *r = c;
}
GP4_IMPL(0x0053f178, FUN_0053f178, "regs(edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+slots_007ab1a4; emu=skip:win32 PeekMessageA")
