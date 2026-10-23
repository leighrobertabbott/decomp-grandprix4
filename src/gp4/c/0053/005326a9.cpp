#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sets the item flags of the chain at 0x00850a30 for the current game mode [0x007ad898]: the
// 64-bit mask edx:eax picks which items are switched on (a set bit) or off (a clear bit) by the walk
// 0x0053e4e5. Mode 5 gives eax = 0xfffffff0 and edx = 0x6f; mode 0 gives eax = 0xfffe0000 and edx = 0;
// modes 1..3 give eax = 0 and edx = 7; any other mode gives eax = 0x1ffe0004 and edx = 7. When the byte
// [0x007ad8b4] is zero the bits 0x1c000 are also set in eax. eax and esi are saved and restored around
// the walk; edx keeps the mask. The flags are those the walk leaves.
// FUNCTION: GP4 0x005326a9
void __cdecl FUN_005326a9(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    uint32_t low = 0u;
    uint32_t high = 0u;
    const uint32_t mode = GP4_GLOBAL(uint32_t, 0x007ad898);
    if (mode == 5u) {
        low |= 0xfffffff0u;
        high |= 0x6fu;
    } else if (mode == 0u) {
        low |= 0xfffe0000u;
    } else if (mode == 1u) {
        high |= 7u;
    } else if (mode == 2u) {
        high |= 7u;
    } else if (mode == 3u) {
        high |= 7u;
    } else {
        low |= 0x1ffe0004u;
        high |= 7u;
    }
    const uint8_t metric = GP4_GLOBAL(uint8_t, 0x007ad8b4);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(metric, 0u));
    if (metric == 0u) {
        low |= 0x1c000u;
    }
    c.esi = 0x00850a30u;
    c.eax = low;
    c.edx = high;
    gp4::call_regs(0x0053e4e5, c);

    r->edx = c.edx;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x005326a9, FUN_005326a9, "regs() -> (edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007ad898:u32{=0,1,2,3,4,5}, 0x007ad8b4:u8{=0,1}, 0x00850a30:nptr[0x28]:layout=snode1_0053e56a}")
