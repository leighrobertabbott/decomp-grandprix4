#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the text of one entry of the 0x34-byte record table at 0x00ae6b68 for the item record at esi
// (index = dword +0x26; +0xe points at a 16-byte key). First 0x00543794 queues the item's rectangle
// (leaving ebx/eax/ebp/ecx = x0/key/x1/y1). Entry dwords +0..+0xc all zero: only the first item
// (index 0) draws, the text id 0x835 (via 0x0054d1ad) with ebx + 4. Otherwise, when the 16-byte key at
// [esi + 0xe] equals the first four dwords of the entry (repe cmpsd) the highlight box is drawn with
// 0x00531af4 (colour words 0x7c00 and the key), then ebx + 0x14 and the entry's text at +0x10 are
// printed (0x0054d70a, 0x0054cb7e, 0x0054d211). 0x00531b03/0x00531b2e/0x0054d70a are bare `ret`s.
// Both pushal/popal pairs restore every register; the flags are those the last callee leaves.
// FUNCTION: GP4 0x00540b0c
void __cdecl FUN_00540b0c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x00543794, c);

    const uint32_t rec = r->esi;
    const uint32_t index = GP4_FIELD(uint32_t, rec, 0x26);
    const uint32_t entry = index * 0x34u + 0x00ae6b68u;
    c.edi = entry;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(index * 0x34u, 0x00ae6b68u));

    const uint32_t d0 = GP4_FIELD(uint32_t, entry, 0);
    const uint32_t d1 = GP4_FIELD(uint32_t, entry, 4);
    const uint32_t d2 = GP4_FIELD(uint32_t, entry, 8);
    const uint32_t d3 = GP4_FIELD(uint32_t, entry, 0xc);
    const uint32_t any = d0 | d1 | d2 | d3;
    c.edx = any;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(any, 0u));

    if (any == 0u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(index, 0u));
        if (index == 0u) {
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 4u));
            c.ebx += 4u;
            gp4::call_regs(0x0054d70a, c);
            gp4::call_regs(0x0054cb7e, c);
            gp4::Regs d = c;
            d.esi = 0x835u;
            gp4::call_regs(0x0054d1ad, d);
            gp4::call_regs(0x0054d211, d);
            c.eflags = d.eflags;
        }
    } else {
        // pushal ; repe cmpsd ; popal
        const uint32_t key = GP4_FIELD(uint32_t, rec, 0xe);
        const uint32_t step = ((c.eflags & 0x400u) != 0u) ? 0xfffffffcu : 4u;
        bool equal = true;
        uint32_t cmpFlags = c.eflags;
        for (uint32_t i = 0u; i != 4u; ++i) {
            const uint32_t a = GP4_FIELD(uint32_t, key + i * step, 0);
            const uint32_t b = GP4_FIELD(uint32_t, entry + i * step, 0);
            cmpFlags = gp4::flags::sub32(a, b);
            if (a != b) {
                equal = false;
                break;
            }
        }
        c.eflags = gp4::flags::merge(c.eflags, cmpFlags);

        if (equal) {
            gp4::Regs d = c;
            d.edx = d.eax;
            gp4::call_regs(0x00531b03, d);
            const uint32_t saved = d.eax;
            d.eax = 0x7c00u;
            gp4::call_regs(0x00531af4, d);
            d.eax = d.edx;
            d.ebx += 3u;
            d.eax += 3u;
            d.ebp = d.ebx + 0xau;
            d.ecx = d.eax + 0xau;
            gp4::call_regs(0x00531b2e, d);
            d.eax = saved;
            gp4::call_regs(0x00531af4, d);
            c.eflags = d.eflags;
        }

        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 0x14u));
        c.ebx += 0x14u;
        gp4::call_regs(0x0054d70a, c);
        gp4::call_regs(0x0054cb7e, c);
        gp4::Regs d = c;
        d.esi = entry + 0x10u;
        gp4::call_regs(0x0054d211, d);
        c.eflags = d.eflags;
    }

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00540b0c, FUN_00540b0c, "regs(ebx:u32, ecx:u32, edx:u32, esi:ptr[0x30]:{4*10/1:u8{=0,1,0xff}, 0xe:ptr[0x20]:{0:u32{=0,1}, 4:u32{=0,1}, 8:u32{=0,1}, 0xc:u32{=0,1}}, 0x26:u32[0..3]}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211+script_all_00835846; gfields={0x00ae6b68*208/1:u8{=0,0x20,0x41,0x42}, 0x00ae6b68*4/0x34:u32{=0,1}, 0x00ae6b6c*4/0x34:u32{=0,1}, 0x00ae6b70*4/0x34:u32{=0,1}, 0x00ae6b74*4/0x34:u32{=0,1}, 0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
