#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the visible rows of the slot list inside the rectangle of the menu item esi (words +4 x,
// +6 y, +8, +0xa; the dword +0xe points at the list state: +0 = first row * 2 + the sub-row bits,
// +8 = rows * 2). pushal/popal wrapper: every register comes back, only the flags (those the final
// colour setter 0x0054cc96 leaves) remain.
//   - [0x0083080c] = the number of used slots (0x005419ea); the rectangle goes to 0x00830018..24,
//     into the sorted draw list (0x00549db9) and the latch 0x0054cd42;
//   - rows = min(([state+8] >> 1) + 1, used); when nonzero the row index [0x00830810] starts at
//     [state] >> 1, the text cursor y is the item's y less (([state] << 3) & 0xf) and each row is drawn by
//     0x0054098f until the row count runs out or the index reaches the used count;
//   - the latch is released (0x0054cd61) and the colour 0x7fff is set.
// FUNCTION: GP4 0x005408e2
void __cdecl FUN_005408e2(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x005419ea, c);
    GP4_GLOBAL(uint32_t, 0x0083080c) = c.eax;
    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);

    const uint32_t item = c.esi;
    c.ebx = GP4_FIELD(uint16_t, item, 4);
    c.eax = GP4_FIELD(uint16_t, item, 6);
    c.ebp = GP4_FIELD(uint16_t, item, 8);
    c.ecx = GP4_FIELD(uint16_t, item, 0xa);
    GP4_GLOBAL(uint32_t, 0x00830018) = c.ebx;
    GP4_GLOBAL(uint32_t, 0x0083001c) = c.eax;
    GP4_GLOBAL(uint32_t, 0x00830020) = c.ebp;
    GP4_GLOBAL(uint32_t, 0x00830024) = c.ecx;
    gp4::call_regs(0x00531b3d, c);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x0054cd42, c);

    c.edi = GP4_FIELD(uint32_t, item, 0xe);
    c.ecx = (GP4_FIELD(uint32_t, c.edi, 8) >> 1) + 1u;
    if (c.ecx > GP4_GLOBAL(uint32_t, 0x0083080c)) {
        c.ecx = GP4_GLOBAL(uint32_t, 0x0083080c);
    }
    if (c.ecx != 0u) {
        c.edx = GP4_FIELD(uint32_t, c.edi, 0);
        c.ebx = c.edx;
        c.edx >>= 1;
        GP4_GLOBAL(uint32_t, 0x00830810) = c.edx;
        c.ebx = (c.ebx << 3) & 0xfu;
        c.eax -= c.ebx;
        gp4::call_regs(0x0054cbd1, c);
        for (;;) {
            gp4::call_regs(0x0054098f, c);
            GP4_GLOBAL(uint32_t, 0x00830810) += 1u;
            c.eax = GP4_GLOBAL(uint32_t, 0x00830810);
            c.ecx -= 1u;
            if (c.ecx == 0u) {
                break;
            }
            if (c.eax == GP4_GLOBAL(uint32_t, 0x0083080c)) {
                break;
            }
        }
    }

    gp4::call_regs(0x0054cd61, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    // popal: every register comes back, the flags stay.
    r->eflags = c.eflags;
}
GP4_IMPL(0x005408e2, FUN_005408e2, "regs(esi:ptr[0x20]:{4:u16, 6:u16, 8:u16, 0xa:u16, 0xe:ptr[0x20]:{0:u32[0..48], 8:u32[0..60]}}, edx:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a+kind_00541cdb+slotsel_00540884+host_00b1bb40+list_00549db9+pool_00549db9+script_all_00835846+textout_0054d211+log_004fd730; gfields={0x007c2a1c*22/1:u8[0..21], 0x007c2a48*22/1:u8}")
