#include <gp4/gp4.h>
#include <gp4/flags.h>

// lodsb: al = [esi], esi steps by one (backwards when the direction flag is set).
static inline void Lodsb(gp4::Regs& c) {
    c.eax = (c.eax & ~0xffu) | GP4_FIELD(uint8_t, c.esi, 0);
    c.esi += ((c.eflags & 0x400u) != 0u) ? 0xffffffffu : 1u;
}

// Draws the text-entry field (text buffer 0x0082811f, cursor [0x008280ed], length [0x008280f5], field box
// [0x008280dd], [0x008280e1], [0x008280e5], [0x008280e9], scroll offset [0x0082811b], pixel position
// [0x00828113] / [0x00828117]). The box (each side moved in by 3) is latched with 0x0054cd42. The text width up to
// the cursor (0x0054d6f3, a bare `ret` here: eax stays the box x + 3) keeps the scroll offset
// [0x0082811b] (a multiple of 0x40) so that the cursor stays inside the field. While the replace latch
// [0x00828101] is 0xff and the text extends past the suffix [0x008280f9], the selection rectangle is
// announced (0x00531af4 with eax = 0x1f, 0x00531b2e). The text cursor goes to (x - scroll, y) (0x0054cb7e), the
// characters before the cursor are drawn one by one (0x0054d3a1), then the character under the cursor with the
// highlight colour (0x7c00 when bit 2 of [0x0081e5bc] is set and the latch is 0xff, else 0x7fff, via 0x0054cc96)
// and the rest of the text with the colour restored (0x0054cd22 / 0x0054cc96). 0x0054cd61 releases the latch.
// One register block is threaded through every call; the flags are those of the last callee.
// FUNCTION: GP4 0x00533e4b
void __cdecl FUN_00533e4b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.ebx = GP4_GLOBAL(uint32_t, 0x008280dd) + 3u;
    c.eax = GP4_GLOBAL(uint32_t, 0x008280e1) + 3u;
    c.ebp = GP4_GLOBAL(uint32_t, 0x008280e5) - 3u;
    c.ecx = GP4_GLOBAL(uint32_t, 0x008280e9) - 3u;
    gp4::call_regs(0x0054cd42, c);

    c.esi = 0x0082811fu;
    c.ecx = GP4_GLOBAL(uint32_t, 0x008280ed) + 1u;
    gp4::call_regs(0x0054d6f3, c);

    const uint32_t width = c.eax;
    int32_t left = static_cast<int32_t>(width + GP4_GLOBAL(uint32_t, 0x00828113) - GP4_GLOBAL(uint32_t, 0x008280dd) - 4u);
    if (left < 0) {
        left = 0;
    }
    if (left < static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x0082811b))) {
        GP4_GLOBAL(uint32_t, 0x0082811b) = static_cast<uint32_t>(left) & 0xffffffc0u;
    }
    uint32_t right = width + GP4_GLOBAL(uint32_t, 0x00828113) - GP4_GLOBAL(uint32_t, 0x008280e5);
    if (static_cast<int32_t>(right) > static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x0082811b))) {
        right = (right + 0x3fu) & 0xffffffc0u;
        GP4_GLOBAL(uint32_t, 0x0082811b) = right;
    }
    c.eax = right;

    if (GP4_GLOBAL(uint8_t, 0x00828101) == 0xffu) {
        c.eax = 0x1fu;
        gp4::call_regs(0x00531af4, c);
        c.esi = 0x0082811fu;
        const uint32_t length = GP4_GLOBAL(uint32_t, 0x008280f5);
        const uint32_t suffix = GP4_GLOBAL(uint32_t, 0x008280f9);
        c.ecx = length - suffix;
        if (static_cast<int32_t>(length) > static_cast<int32_t>(suffix)) {
            gp4::call_regs(0x0054d6f3, c);
            c.ebx = GP4_GLOBAL(uint32_t, 0x00828113);
            c.ebp = c.ebx;
            c.ebp = c.ebp + c.eax;
            c.ebp = c.ebp - 1u;
            if (static_cast<int32_t>(c.ebp) >= static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x008280e5))) {
                c.ebp = GP4_GLOBAL(uint32_t, 0x008280e5);
            }
            c.eax = GP4_GLOBAL(uint32_t, 0x00828117);
            c.ecx = c.eax;
            c.ecx = c.ecx + GP4_GLOBAL(uint32_t, 0x00833f58);
            c.ecx = c.ecx - 1u;
            gp4::call_regs(0x00531b2e, c);
        }
    }

    c.ebx = GP4_GLOBAL(uint32_t, 0x00828113) - GP4_GLOBAL(uint32_t, 0x0082811b);
    c.eax = GP4_GLOBAL(uint32_t, 0x00828117);
    gp4::call_regs(0x0054cb7e, c);

    c.esi = 0x0082811fu;
    c.ecx = GP4_GLOBAL(uint32_t, 0x008280ed);
    if (c.ecx != 0u) {
        do {
            Lodsb(c);
            gp4::call_regs(0x0054d3a1, c);
            c.ecx = c.ecx - 1u;
        } while (c.ecx != 0u);
    }

    gp4::call_regs(0x0054cd22, c);
    const uint32_t saved = c.eax;
    c.eax = 0x7fffu;
    if ((GP4_GLOBAL(uint32_t, 0x0081e5bc) & 4u) != 0u) {
        c.eax = 0u;
        if (GP4_GLOBAL(uint8_t, 0x00828101) == 0xffu) {
            c.eax = 0x7c00u;
        }
    }
    gp4::call_regs(0x0054cc96, c);
    Lodsb(c);
    gp4::call_regs(0x0054d3a1, c);
    c.eax = saved;
    gp4::call_regs(0x0054cc96, c);

    const uint32_t remaining = GP4_GLOBAL(uint32_t, 0x008280f5) - GP4_GLOBAL(uint32_t, 0x008280ed);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(remaining, 1u));
    c.ecx = remaining - 1u;
    if (c.ecx != 0u) {
        do {
            Lodsb(c);
            gp4::call_regs(0x0054d3a1, c);
            c.ecx = c.ecx - 1u;
        } while (c.ecx != 0u);
    }
    gp4::call_regs(0x0054cd61, c);
    *r = c;
}
GP4_IMPL(0x00533e4b, FUN_00533e4b, "regs(edx:u32) -> (eax, ebx, ecx, esi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=log_004fd730; gfields={0x008280ed:u32{=0,1,2,5,0x1f,0x20,0x20}, 0x008280f5:u32{=0x21,0x21,0x22,0x30,0x40}, 0x008280f9:u32{=0,4,0x40,0x7fffffff,0x80000000}, 0x00828101:u8{=0xff,0xff,0,1}, 0x0081e5bc:u32{=0,4,0xffffffff,0x10,0x14}, 0x00828113:u32{=0,0x20,0x100,0x7ffffff0}, 0x008280e5:u32{=0,0x10,0x40,0x200,0xffffffff}, 0x0082811f*0x41/1:u8, 0x00669ed8:u32{=0xffffffff,0xffffffff,0,1,2,7,0x40}}")
