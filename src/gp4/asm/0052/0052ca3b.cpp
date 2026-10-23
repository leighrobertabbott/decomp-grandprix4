#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the captions of a box record (esi) from the 16-byte entry table at 0x0081dca5 (kinds 0..2 are
// drawn, the first kind >= 3 ends the table). The four words +4, +6, +8, +0xa
// (ebx, eax, ebp, ecx) are queued as a sort-list node with 0x00549db9 and latched as the text clip box with
// 0x0054cd42 (cleared again with 0x0054cd61 at the end); 0x00531b3d is a bare `ret`. For each entry the row
// is y = [entry + 8] - [0x0081e2b9] + eax; it is drawn only if y + 0x24 > eax and y < ecx (signed): y is
// stored with 0x0054cbd1, the colour word [entry + 2] set with 0x0054cc96 (edx = y), x = ebx + [entry + 4],
// the text id [entry + 0xc] looked up with 0x0054d1ad, and kind 0 stores x as the text cursor (0x0054cbca)
// while kinds 1 and 2 call the empty routines 0x0054d707 / 0x0054d708; then the text is printed with
// 0x0054d211. pushal/popal restore every register; the flags are those of the loop's final
// `cmp byte [edi], 3`.
// FUNCTION: GP4 0x0052ca3b
void __cdecl FUN_0052ca3b(gp4::Regs* r) {
    const uint32_t record = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 0xa);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x00531b3d, c);
    gp4::call_regs(0x0054cd42, c);

    uint32_t entry = 0x0081dca5u;
    uint32_t kind = GP4_FIELD(uint8_t, entry, 0);
    while (kind < 3u) {
        const uint32_t shifted = GP4_FIELD(uint32_t, entry, 8) - GP4_GLOBAL(uint32_t, 0x0081e2b9) + c.eax + 0x24u;
        if (static_cast<int32_t>(shifted) > static_cast<int32_t>(c.eax)) {
            const uint32_t y = shifted - 0x24u;
            if (static_cast<int32_t>(y) < static_cast<int32_t>(c.ecx)) {
                gp4::Regs t = c;
                t.edx = y;
                t.edi = entry;
                t.eax = y;
                gp4::call_regs(0x0054cbd1, t);
                t.eax = GP4_FIELD(uint16_t, entry, 2);
                gp4::call_regs(0x0054cc96, t);
                t.ebx += GP4_FIELD(uint32_t, entry, 4);
                t.esi = GP4_FIELD(uint32_t, entry, 0xc);
                gp4::call_regs(0x0054d1ad, t);
                if (kind == 0u) {
                    gp4::call_regs(0x0054cbca, t);
                    gp4::call_regs(0x0054d211, t);
                } else if (kind == 1u) {
                    gp4::call_regs(0x0054d707, t);
                    gp4::call_regs(0x0054d211, t);
                } else if (kind == 2u) {
                    gp4::call_regs(0x0054d708, t);
                    gp4::call_regs(0x0054d211, t);
                }
            }
        }
        entry += 0x10u;
        kind = GP4_FIELD(uint8_t, entry, 0);
    }
    gp4::cdecl_<0x0054cd61, void>();

    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(kind, 3u));
}
GP4_IMPL(0x0052ca3b, FUN_0052ca3b, "regs(esi:ptr[0x10]:{4:u16,6:u16,8:u16,0xa:u16}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211+script_all_00835846; gfields={0x0081dca5*5/0x10:u8{=0,1,2,3}, 0x0081dcf5:u8{=3}, 0x0081dca7*5/0x10:u16{=0x7fff,0x1234,0}, 0x0081dca9*5/0x10:i32{=0,5,-5,0x20}, 0x0081dcad*5/0x10:i32{=-0x30,-0x10,0,0x10,0x30,0x100}, 0x0081dcb1*5/0x10:u32{=0,1,2,0x100,0xc3f}, 0x0081e2b9:i32{=0,0x10,-0x10,0x40}, 0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
