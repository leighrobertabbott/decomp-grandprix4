#include <gp4/gp4.h>
#include <gp4/flags.h>

// Paints a menu item (esi) unless bit 4 of its flag byte +0x1f is set. The text colour is set to 0x7fff
// (0x5298 when bit 5 is set) by 0x0054cc96, the item rectangle (words +4/+6/+8/+10) is queued by the
// sorted-pool insert 0x00549db9 and, shrunk by two pixels, latched by 0x0054cd42. The empty routine
// 0x00531b31 is called with edx = the frame style handler 0x53197f / 0x531913 (item kind +0xc equals the
// selected kind [0x0082fd45]; 0x53197f when [0x007aafd3] is 0xff and neither [0x007ab1a0] nor
// [0x007aafe0] is) or 0x531a6f / 0x5319eb (other kinds, by bit 5). The registers saved by the inner pushal
// come back, then the cursor is placed at (x + 3, y + 3) by 0x0054cb7e, the label pointer [esi + 0xe] is
// drawn by 0x0054d211, the latch flag is cleared by 0x0054cd61 and the colour is reset to 0x7fff.
// pushal/popal restore every register; the flags are those of the test that skipped the item or the last
// add of 0x0054cc96.
// FUNCTION: GP4 0x0053ac2b
void __cdecl FUN_0053ac2b(gp4::Regs* r) {
    uint8_t* item = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->esi));
    const uint8_t bits = GP4_FIELD(uint8_t, item, 0x1f);
    if ((bits & 0x10u) != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(bits & 0x10u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = ((bits & 0x20u) != 0u) ? 0x5298u : 0x7fffu;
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
        if (GP4_FIELD(uint8_t, item, 0xc) == GP4_GLOBAL(uint8_t, 0x0082fd45)) {
            if (GP4_GLOBAL(uint8_t, 0x007aafd3) == 0xffu && GP4_GLOBAL(uint8_t, 0x007ab1a0) != 0xffu &&
                GP4_GLOBAL(uint8_t, 0x007aafe0) != 0xffu) {
                t.edx = 0x0053197fu;
            } else {
                t.edx = 0x00531913u;
            }
        } else if ((bits & 0x20u) != 0u) {
            t.edx = 0x00531a6fu;
        } else {
            t.edx = 0x005319ebu;
        }
        gp4::call_regs(0x00531b31, t);
    }

    c.edx = 0x66u;
    gp4::call_regs(0x00531b37, c);
    c.ebx += 3u;
    c.eax += 3u;
    gp4::call_regs(0x0054cb7e, c);
    c.esi = GP4_FIELD(uint32_t, item, 0xe);
    gp4::call_regs(0x0054d211, c);
    gp4::call_regs(0x0054cd61, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053ac2b, FUN_0053ac2b, "regs(esi:ptr[0x40]:{*bytes, 0xc:u8{=0,1,2}, 0xe:ptr[0x40]:u8{=0x20,0x41,0x42,0}, 0x1f:u8{=0,0x10,0x20,0x30,0x0f,0x2f}}, ebx:u32, ecx:u32, edx:u32) -> (cf, pf, af, zf, sf, of); globals=layout=textout_0054d211+list_00549db9; gfields={0x0082fd45:u8{=0,1,2}, 0x007aafd3:u8{=0xff,0xff,0,1}, 0x007ab1a0:u8{=0xff,0xff,0,1}, 0x007aafe0:u8{=0xff,0xff,0,1}, 0x00822248:i32{=0,1,0x100,0x7fff,0x8000,0x10000}}")
