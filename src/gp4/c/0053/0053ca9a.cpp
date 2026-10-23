#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu open: prepares the current menu [0x0082fd34] (a list of items linked through +0, ended by 0
// or by the header 0x00838c94). The cursor flag [0x0082fd5e] is cleared unless bit 0x20 of the
// header's byte +0x11 is set, then the frame-slot maintenance 0x005284fc / 0x005285f3 runs. The items
// are counted (header excluded) into [0x0082fd52]; when the cursor flag is set the header's list at
// +0x1c is terminated with 0x00838d9e (set when empty or already terminated, otherwise the last
// link of the chain is replaced). Finally [0x0082fd52] - [0x0082fd56] items are visited with `loop`
// and eax receives the 1-based index of the last one whose byte +0x1e has bit 0x80 (eax is kept when
// none has); the result goes to [0x0082fd5a]. ebx ends as the visit count, ecx = 0 and esi = the
// last item; the flags are those of the last `test byte [esi + 0x1e], 0x80`.
// FUNCTION: GP4 0x0053ca9a
void __cdecl FUN_0053ca9a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    uint32_t menu = GP4_GLOBAL(uint32_t, 0x0082fd34);
    if ((GP4_FIELD(uint8_t, menu, 0x11) & 0x20u) == 0u) {
        GP4_GLOBAL(uint8_t, 0x0082fd5e) = 0u;
    }
    c.esi = menu;
    gp4::call_regs(0x005284fc, c);
    gp4::call_regs(0x005285f3, c);

    uint32_t count = 0u;
    uint32_t node = menu;
    while (node != 0x00838c94u && node != 0u) {
        ++count;
        node = GP4_FIELD(uint32_t, node, 0);
    }
    --count;
    GP4_GLOBAL(uint32_t, 0x0082fd52) = count;

    if (GP4_GLOBAL(uint8_t, 0x0082fd5e) != 0u) {
        menu = GP4_GLOBAL(uint32_t, 0x0082fd34);
        const uint32_t sub = GP4_FIELD(uint32_t, menu, 0x1c);
        if (sub == 0u || sub == 0x00838d9eu) {
            GP4_FIELD(uint32_t, menu, 0x1c) = 0x00838d9eu;
        } else {
            uint32_t last = sub;
            for (;;) {
                const uint32_t next = GP4_FIELD(uint32_t, last, 0);
                if (next == 0u || next == 0x00838d9eu) {
                    break;
                }
                last = next;
            }
            GP4_FIELD(uint32_t, last, 0) = 0x00838d9eu;
        }
    }

    uint32_t remaining = GP4_GLOBAL(uint32_t, 0x0082fd52) - GP4_GLOBAL(uint32_t, 0x0082fd56);
    uint32_t item = GP4_GLOBAL(uint32_t, 0x0082fd34);
    uint32_t index = 0u;
    uint32_t eax = c.eax;
    uint32_t arith = 0u;
    do {
        item = GP4_FIELD(uint32_t, item, 0);
        ++index;
        const uint32_t held = GP4_FIELD(uint8_t, item, 0x1e) & 0x80u;
        arith = gp4::flags::logic8(held);
        if (held != 0u) {
            eax = index;
        }
        --remaining;
    } while (remaining != 0u);
    GP4_GLOBAL(uint32_t, 0x0082fd5a) = eax;

    c.eax = eax;
    c.ebx = index;
    c.ecx = 0u;
    c.esi = item;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    *r = c;
}
GP4_IMPL(0x0053ca9a, FUN_0053ca9a, "regs(eax:u32) -> (eax, ebx, ecx, esi, cf, pf, af, zf, sf, of); globals=layout=keys_0052848b+frames_008174f8+mode_007aafd3+flag_007ab020+cell_0053ae38+drv22_0052d402; gfields={0x0082fd34:u32{=0x84300a}, 0x0082fd5e:u8{=0,1,1,1}, 0x0084301b:u8{=0,0x20,0x20,0x30}, 0x00843026:u32{=0,0,0x838d9e,0xa21000,0xa21000}, 0x00a21000:u32{=0,0x838d9e,0xa21040,0xa21040}, 0x00a21040:u32{=0,0x838d9e}, 0x00843224:u32{=0,0,0x838c94},0x0082fd56:u32[0..12], 0x0084305e*6/0x26:u8{=0,0x80,0x80,0xc0,0x40,0x81}, 0x00843146*7/0x2a:u8{=0,0x80,0x80,0xc0,0x40,0x81}}")
