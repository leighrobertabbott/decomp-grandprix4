#include <gp4/gp4.h>
#include <gp4/flags.h>

// Variant of the menu item drawer 0x0053b00d (esi = the item record) that always uses the highlight word 0x2108
// for the frame. Skipped when bit 4 of the flag byte [esi + 0x1f] is set (then the flags of that `test` are all
// that remains). The colour is 0x7fff, or 0x5298 when bit 5 of the flag byte is set (0x0054cc96). The four words
// +4, +6, +8, +0xa (ebx, eax, ebp, ecx) are queued as a sort-list node with 0x00549db9 and latched with
// 0x0054cd42. When the byte [esi + 0xc] equals the byte [0x0082fd45] the frame word 0x2108 is stored with
// 0x00531af4 (the three bytes at 0x007aafd3 / 0x007ab1a0 / 0x007aafe0 only choose between two identical
// `mov eax, 0x2108` arms); otherwise the empty 0x00531b3d runs. ebx + 2 becomes the text cursor x
// (0x0054cbca). The label is the string pointer at index [esi + 0x26] + first dword of the table [esi + 0xe]
// (limit in its second dword, pointers from +0xc): when that index is below the limit it is drawn with
// 0x0054d211 after the colour 0x7fff (a leading byte 3) or 0x03ff, skipping its first byte. The text flag is
// cleared (0x0054cd61) and the colour reset to 0x7fff. pushal/popal restore every register; the flags are
// those the last 0x0054cc96 leaves.
// FUNCTION: GP4 0x0053b092
void __cdecl FUN_0053b092(gp4::Regs* r) {
    const uint32_t record = r->esi;
    const uint32_t flagByte = GP4_FIELD(uint8_t, record, 0x1f);
    if ((flagByte & 0x10u) != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(flagByte & 0x10u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(flagByte & 0x10u));
    c.eax = 0x7fffu;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(flagByte & 0x20u));
    if ((flagByte & 0x20u) != 0u) {
        c.eax = 0x5298u;
    }
    gp4::call_regs(0x0054cc96, c);

    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 0xa);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x0054cd42, c);

    // push eax; mov ah, [esi + 0xc]; cmp ah, [0x82fd45]; stc / clc; pop eax
    const uint32_t kind = GP4_FIELD(uint8_t, record, 0xc);
    const uint32_t mark = GP4_GLOBAL(uint8_t, 0x0082fd45);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(kind, mark));
    if (kind == mark) {
        c.eflags |= gp4::CF;
        const uint32_t savedEax = c.eax;

        // the two arms below both load 0x2108
        uint32_t cmpFlags = gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007aafd3), 0xffu);
        bool carry = false;
        if (GP4_GLOBAL(uint8_t, 0x007aafd3) == 0xffu) {
            cmpFlags = gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007ab1a0), 0xffu);
            if (GP4_GLOBAL(uint8_t, 0x007ab1a0) != 0xffu) {
                cmpFlags = gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007aafe0), 0xffu);
                carry = GP4_GLOBAL(uint8_t, 0x007aafe0) != 0xffu;
            }
        }
        c.eflags = gp4::flags::merge(c.eflags, (cmpFlags & ~gp4::CF) | (carry ? gp4::CF : 0u));
        c.eax = 0x2108u;
        gp4::call_regs(0x00531af4, c);
        c.eax = savedEax;
        gp4::call_regs(0x00531b2e, c);
    } else {
        c.eflags &= ~gp4::CF;
        gp4::call_regs(0x00531b3d, c);
    }
    gp4::call_regs(0x0054d70a, c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 2u));
    c.ebx += 2u;
    gp4::call_regs(0x0054cbca, c);

    const uint32_t table = GP4_FIELD(uint32_t, record, 0xe);
    uint32_t index = GP4_FIELD(uint32_t, record, 0x26);
    const uint32_t first = GP4_FIELD(uint32_t, table, 0);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(index, first));
    index += first;
    const uint32_t limit = GP4_FIELD(uint32_t, table, 4);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(index, limit));
    if (index < limit) {
        const uint32_t text = GP4_FIELD(uint32_t, table + 0xcu + index * 4u, 0);
        c.eax = 0x7fffu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_FIELD(uint8_t, text, 0), 3u));
        if (GP4_FIELD(uint8_t, text, 0) != 3u) {
            c.eax = 0x03ffu;
        }
        gp4::call_regs(0x0054cc96, c);
        gp4::Regs d = c;
        d.esi = text + 1u;
        gp4::call_regs(0x0054d211, d);
        c.eflags = d.eflags;
    }
    gp4::call_regs(0x0054cd61, c);

    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053b092, FUN_0053b092, "regs(ebx:u32, ecx:u32, edx:u32, esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16,0xc:u8{=0,1,2},0xe:ptr[0x40]:{0:u32{=0,1,2},4:u32{=0,1,2,3,4},0xc*6/4:ptr[0x40]:u8{0x03,0x20,0x41,0x42,0}},0x1f:u8{=0,0x10,0x20,0x30,0x80,0x90,0xa0,0xb0},0x26:u32{=0,1,2}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211; gfields={0x0082fd45:u8{=0,1,2}, 0x007aafd3:u8{=0xff,0xff,0}, 0x007ab1a0:u8{=0xff,0}, 0x007aafe0:u8{=0xff,0}}")
