#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the label of a menu item (esi) clipped to its rectangle. The colour is 0x6739 when the item kind
// (byte +0xc) equals the selected kind [0x0082fd45], else 0x7fff (0x0054cc96). The rectangle words +4, +6,
// +8, +0xa (ebx, eax, ebp, ecx) are queued by 0x00549db9 and, shrunk by two pixels, latched by 0x0054cd42
// (inside pushal/popal); the text cursor x becomes +4 + 2 (0x0054cbca). When x + width + 10 is still
// below the right edge (+8) the label string [esi + 0xe] is drawn at once (0x0054d211). Otherwise it is
// expanded to the buffer 0x00823100 (0x0054d7c0); with at least two backslashes in the expanded text
// the part after the first backslash is shortened to the ellipsis string 0x24e (0x0054d905 drops the
// middle run, the strlen 0x0054d8d0 and the insert 0x0054d8de make room for it before it is copied over
// the text). The text is then drawn character by character (0x0054d3a1 and the cursor reload 0x0054cc2a)
// while the cursor + 0x10 stays below the right edge; at the edge the ellipsis string is drawn through
// 0x0054d1a2 and the loop ends. The text flag is cleared (0x0054cd61) and the colour reset to 0x7fff.
// pushal/popal restore every register; the flags are those the last 0x0054cc96 leaves.
// FUNCTION: GP4 0x0053b16e
void __cdecl FUN_0053b16e(gp4::Regs* r) {
    uint8_t* item = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->esi));
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    c.eax = (GP4_FIELD(uint8_t, item, 0xc) == GP4_GLOBAL(uint8_t, 0x0082fd45)) ? 0x6739u : 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    c.ebx = GP4_FIELD(uint16_t, item, 4);
    c.eax = GP4_FIELD(uint16_t, item, 6);
    c.ebp = GP4_FIELD(uint16_t, item, 8);
    c.ecx = GP4_FIELD(uint16_t, item, 0xa);
    gp4::call_regs(0x00549db9, c);

    {
        gp4::Regs t = c;
        t.ebx += 2u;
        t.eax += 2u;
        t.ebp -= 2u;
        t.ecx -= 2u;
        gp4::call_regs(0x0054cd42, t);
        gp4::call_regs(0x0054a1d7, t);
    }

    c.edx = 0x66u;
    gp4::call_regs(0x00531b37, c);
    gp4::call_regs(0x0054d70a, c);
    c.ebx += 2u;
    gp4::call_regs(0x0054cbca, c);
    c.esi = GP4_FIELD(uint32_t, item, 0xe);
    gp4::call_regs(0x0054d6f2, c);
    c.eax = c.eax + c.ebx + 8u;

    if (c.eax < c.ebp) {
        gp4::call_regs(0x0054d211, c);
    } else {
        c.edi = 0x00823100u;
        gp4::call_regs(0x0054d7c0, c);

        uint32_t position = 0x008230ffu;
        uint32_t slashes = 0u;
        uint32_t first = 0u;
        uint32_t last = 0u;
        do {
            position += 1u;
            if (*reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(position)) == 0x5cu) {
                slashes += 1u;
                if (slashes == 1u) {
                    first = position + 1u;
                } else {
                    last = position;
                }
            }
        } while (*reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(position)) != 0u);
        c.esi = position;
        c.ecx = slashes;
        c.ebx = first;
        c.edx = last;

        if (slashes >= 2u) {
            c.esi = c.ebx;
            c.eax = c.edx - c.ebx;
            gp4::call_regs(0x0054d905, c);
            c.esi = 0x24eu;
            gp4::call_regs(0x0054d1ad, c);
            gp4::call_regs(0x0054d8d0, c);
            const uint32_t ellipsis = c.esi;
            c.esi = c.ebx;
            gp4::call_regs(0x0054d8de, c);
            c.edi = c.ebx;
            c.esi = ellipsis;
            while (*reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(c.esi)) != 0u) {
                *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi)) =
                    *reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(c.esi));
                c.esi += 1u;
                c.edi += 1u;
            }
        }

        c.esi = 0x00823100u;
        while (*reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(c.esi)) != 0u) {
            c.eax = (c.eax & 0xffffff00u) | *reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(c.esi));
            c.esi += 1u;
            gp4::call_regs(0x0054d3a1, c);
            gp4::call_regs(0x0054cc2a, c);
            c.ebx += 0x10u;
            if (c.ebx >= c.ebp) {
                c.esi = 0x24eu;
                gp4::call_regs(0x0054d1a2, c);
                break;
            }
        }
    }

    gp4::call_regs(0x0054cd61, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053b16e, FUN_0053b16e, "regs(esi:ptr[0x40]:{*bytes, 0xc:u8{=0,1,2}, 0xe:ptr[0x40]:u8{=0x41,0x5c,0x5c,0x42,0x20,0x5c,0x43,0}}, ebx:u32, ecx:u32, edx:u32) -> (cf, pf, af, zf, sf, of); globals=layout=textout_0054d211+log_004fd730+list_00549db9; gfields={0x0082fd45:u8{=0,1,2}, 0x00669ed8:u32{=0xffffffff,0xffffffff,0,1,2,7,0x40}, 0x0083617e:ptr[0x40]:u8{=0x20,0x41,0x42,0}}")
