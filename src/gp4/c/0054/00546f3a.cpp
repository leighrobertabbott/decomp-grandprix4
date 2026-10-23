#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal/popal register routine: draws a 22-row table of the text layer. When the byte [0x81e4fe] is 0xff it is
// only cleared. Otherwise the block at esi gives the text origin (+4 x, kept in [0x831a83]; +6 y, +8, +0xa) that is
// queued (0x549db9) and latched (0x54cd42); the record [esi + 0xe] gives the first row ([+0] >> 4 into [0x822280];
// its low four bits are subtracted from y for 0x54cbd1) and a row count ([+8] >> 4) + 1 clamped to [0x831a61]
// (left in ecx, unused). For each of the 0x16 rows the byte [0x675958 + row] & 0x3f selects an entry (0 = blank
// row): [0x822278] = entry - 1; the colour is 0x7fff, or with [0x7ad630] set and the entry's byte [0x7c2a48 + i]
// & 0xc0: 0x1f1f ([0xaa3580] = 0xffff) / 0x7e00 when bit 0x40 ([0xaa3580] = 0xffff00); with [0x7ad630] clear,
// & 0xc0 only sets [0xaa3580] = 0xffffff. The row then draws the row number + 1 (0x546795), the text ids
// 0xb90 + i and 0xba6 + 0x5484eb(i) (0x54d1a2), and - when the dword [0x675970 + 4 * i] is below 0x20000000 - the
// value formatted into 0x823100 by 0x547134 ([0x8222ed] == 0) or 0x547166 (the jump table at 0x5470dc,
// index clamped to 1), drawn with 0x54d211. Every row advances [0x822280] and the cursor (0x54cc0a, eax = 0x10).
// 0x54cd61 ends it. The flags are those of the final `dec ecx` (or of the `cmp byte [0x81e4fe], 0xff`).

// FUNCTION: GP4 0x00546f3a
void __cdecl FUN_00546f3a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t state = GP4_GLOBAL(uint8_t, 0x0081e4fe);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(state, 0xffu));
    if (state == 0xffu) {
        GP4_GLOBAL(uint8_t, 0x0081e4fe) = 0u;
    } else {
        const uint32_t block = c.esi;
        c.ebx = GP4_FIELD(uint16_t, block, 4);
        c.eax = GP4_FIELD(uint16_t, block, 6);
        c.ebp = GP4_FIELD(uint16_t, block, 8);
        c.ecx = GP4_FIELD(uint16_t, block, 0xa);
        gp4::call_regs(0x00531b3d, c);
        gp4::call_regs(0x00549db9, c);
        gp4::call_regs(0x0054cd42, c);
        GP4_GLOBAL(uint32_t, 0x00831a83) = c.ebx;

        c.edi = GP4_FIELD(uint32_t, c.esi, 0xe);
        c.ecx = (GP4_FIELD(uint32_t, c.edi, 8) >> 4) + 1u;
        const uint32_t rowLimit = GP4_GLOBAL(uint32_t, 0x00831a61);
        if (c.ecx > rowLimit) {
            c.ecx = rowLimit;
        }
        const uint32_t top = GP4_FIELD(uint32_t, c.edi, 0);
        c.edx = top >> 4;
        GP4_GLOBAL(uint32_t, 0x00822280) = c.edx;
        c.ebx = top & 0xfu;
        c.eax -= c.ebx;
        gp4::call_regs(0x0054cbd1, c);

        for (uint32_t rows = 0x16u; rows != 0u; --rows) {
            c.ecx = rows;
            c.ebx = GP4_GLOBAL(uint32_t, 0x00822280) + 0x00675958u;
            c.eax = GP4_FIELD(uint8_t, c.ebx, 0) & 0x3fu;
            if (c.eax != 0u) {
                c.eax -= 1u;
                GP4_GLOBAL(uint32_t, 0x00822278) = c.eax;
                c.edx = 0x7fffu;
                const uint8_t kind = GP4_ARRAY(const uint8_t, 0x007c2a48)[c.eax];
                if (GP4_GLOBAL(uint8_t, 0x007ad630) != 0u) {
                    if ((kind & 0xc0u) != 0u) {
                        c.edx = 0x1f1fu;
                        GP4_GLOBAL(uint32_t, 0x00aa3580) = 0xffffu;
                        if ((kind & 0x40u) != 0u) {
                            c.edx = 0x7e00u;
                            GP4_GLOBAL(uint32_t, 0x00aa3580) = 0xffff00u;
                        }
                    }
                } else if ((kind & 0xc0u) != 0u) {
                    GP4_GLOBAL(uint32_t, 0x00aa3580) = 0xffffffu;
                }
                c.eax = c.edx;
                gp4::call_regs(0x0054cc96, c);
                c.ebx = GP4_GLOBAL(uint32_t, 0x00831a83);
                gp4::call_regs(0x0054cbca, c);
                c.eax = 7u;
                gp4::call_regs(0x0054cb71, c);

                {
                    const gp4::Regs saved = c;   // pushal ... popal around the row number
                    c.eax = GP4_GLOBAL(uint32_t, 0x00822280) + 1u;
                    gp4::call_regs(0x00546795, c);
                    const uint32_t flags = c.eflags;
                    c = saved;
                    c.eflags = flags;
                }

                c.ebx = GP4_GLOBAL(uint32_t, 0x00831a83) + 0x3du;
                gp4::call_regs(0x0054cbca, c);
                c.eax = 1u;
                gp4::call_regs(0x0054cb71, c);
                c.esi = GP4_GLOBAL(uint32_t, 0x00822278) + 0xb90u;
                gp4::call_regs(0x0054d1a2, c);
                c.ebx = GP4_GLOBAL(uint32_t, 0x00831a83) + 0xefu;
                gp4::call_regs(0x0054cbca, c);
                c.eax = GP4_GLOBAL(uint32_t, 0x00822278);
                gp4::call_regs(0x005484eb, c);
                const uint32_t slot = c.eax;
                c.esi = slot + 0xba6u;
                gp4::call_regs(0x0054d1a2, c);
                c.esi = slot;

                c.edi = 0x00823100u;
                c.esi = (GP4_GLOBAL(uint32_t, 0x00822278) << 2) + 0x00675970u;
                c.eax = GP4_FIELD(uint32_t, c.esi, 0);
                if (c.eax < 0x20000000u) {
                    uint32_t form = GP4_GLOBAL(uint8_t, 0x008222ed);
                    if (form >= 2u) {
                        form = 1u;
                    }
                    c.ebx = (form << 2) + 0x005470dcu;
                    if (form == 0u) {
                        gp4::call_regs(0x00547134, c);
                    } else {
                        gp4::call_regs(0x00547166, c);
                    }
                }
                GP4_FIELD(uint8_t, c.edi, 0) = 0u;
                c.esi = 0x00823100u;
                c.ebx = GP4_GLOBAL(uint32_t, 0x00831a83) + 0x22fu;
                gp4::call_regs(0x0054d708, c);
                gp4::call_regs(0x0054d211, c);
            }
            GP4_GLOBAL(uint32_t, 0x00822280) += 1u;
            c.ebx = 0u;
            c.eax = 0x10u;
            gp4::call_regs(0x0054cc0a, c);
            c.ecx = rows - 1u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(rows, c.eflags));
        }
    }

    gp4::call_regs(0x0054cd61, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00546f3a, FUN_00546f3a, "regs(esi:ptr[0x18]:{4:u16, 6:u16, 8:u16, 0xa:u16, 0xe:ptr[0x10]:{0:u32[0..0x2f], 8:u32}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+script_all_00835846+textout_0054d211; gfields={0x0081e4fe:u8{=0xff,0,0,1}, 0x00675958*24/1:u8{=0,1,2,5,0x16,0x3f,0x40,0x41,0x96,0xd6}, 0x00675970*63/4:u32{=0,1000,5000,360000000,0x1fffffff,0x20000000,0xffffffff}, 0x007c2a48*64/1:u8{=0,0x40,0x80,0xc0,1,0x45,0x96}, 0x008222ed:u8{=0,1,2,5}, 0x007ad630:u8{=0,1}, 0x00831a59:u32{=0,1,100,0x10000000,0xffffffff}, 0x00831a5d:u32{=0,1,3,100,1000}, 0x008222ec:u8{=0xff,0xff,0}, 0x00831a49:u32{=0,100,5000,0x7fffffff,0x80000000}, 0x007ad8ac:u16{=0,1}, 0x00822248:i32, 0x00831a41:u32{=0,1,100,0x10000000,0xffffffff}, 0x0082974a:u8{=0,1,0xff}, 0x00aa2d48:u32}")
