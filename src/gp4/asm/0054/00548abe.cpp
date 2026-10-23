#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the driver times of a list box (esi). The words +4, +6, +8, +0xa (ebx, eax, ebp, ecx) are queued
// with 0x00549db9 and latched as the text clip box with 0x0054cd42 (cleared at the end by 0x0054cd61);
// 0x00531b3d is a bare `ret`. The dword pair behind [esi + 0xe] is a range lo..hi: nothing is drawn unless
// hi > lo (signed). The row count is (hi - lo + 0xf) >> 4, at most 0xf; the first row is the list byte
// 0x00831a69 + (lo >> 4) at y = word6 - (lo & 0xf), ebx = word8 - 4, and each next row is 0x10 lower
// and one byte further. Per row the cursor y is set with 0x0054cbd1 (inside pushal/popal); a list byte
// with a non-zero low six bits k selects the time [0x007c3184 + 4*(k - 1)], from which [0x00831b5c] is
// subtracted unless the flag byte [0x007c2e75] is clear and the row is the first list byte; the time is
// formatted into 0x00823100 (0x0052ad47), the empty 0x0054d708 called and the text printed
// (0x0054d211). There is no pushal at the entry: the colour is finally reset to 0x7fff (0x0054cc96) and
// eax, ebx, ecx, edx, esi, ebp stay as the code left them (ecx = hi - lo when nothing is drawn; after
// the rows ecx = 0, edx = lo & 0xf, esi one past the last list byte); the flags are those of 0x0054cc96.
// FUNCTION: GP4 0x00548abe
void __cdecl FUN_00548abe(gp4::Regs* r) {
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
    gp4::call_regs(0x0054cd42, c);
    gp4::call_regs(0x00531b3d, c);

    c.esi = GP4_FIELD(uint32_t, record, 0xe);
    const uint32_t low = GP4_FIELD(uint32_t, c.esi, 0);
    const uint32_t high = GP4_FIELD(uint32_t, c.esi, 4);
    c.ecx = high - low;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(high, low));
    if (static_cast<int32_t>(high) > static_cast<int32_t>(low)) {
        c.ecx = (c.ecx + 0xfu) >> 4;
        if (c.ecx > 0xfu) {
            c.ecx = 0xfu;
        }
        c.edx = low & 0xfu;
        c.eax -= c.edx;
        c.esi = (low >> 4) + 0x00831a69u;
        c.ebx = c.ebp - 4u;
        do {
            gp4::Regs t = c;
            gp4::call_regs(0x0054cbd1, t);
            t.ecx = GP4_FIELD(uint8_t, t.esi, 0) & 0x3fu;
            if (t.ecx != 0u) {
                t.ecx = (t.ecx - 1u) << 2;
                t.eax = GP4_FIELD(uint32_t, t.ecx + 0x007c3184u, 0);
                if (GP4_GLOBAL(uint8_t, 0x007c2e75) != 0u || t.esi != 0x00831a69u) {
                    t.eax -= GP4_GLOBAL(uint32_t, 0x00831b5c);
                }
                gp4::call_regs(0x0052ad47, t);
                t.esi = 0x00823100u;
                gp4::call_regs(0x0054d708, t);
                gp4::call_regs(0x0054d211, t);
            }
            c.eflags = t.eflags;
            c.eax += 0x10u;
            c.esi += 1u;
            c.ecx -= 1u;
        } while (c.ecx != 0u);
    }

    gp4::call_regs(0x0054cd61, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00548abe, FUN_00548abe, "regs(edx:u32, esi:ptr[0x20]:{4:u16,6:u16,8:u16,0xa:u16,0xe:ptr[8]:{0:i32{=0,1,5,0x10,0x23,0x37},4:i32{=-5,0,0x10,0x1f,0x40,0x100}}}) -> (eax, ebx, ecx, edx, esi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211+script_0054d798+script_0052ad37; gfields={0x007c3184*22/4:u32{=0,1,5,1000,3600000,0x7fffffff,0xffffffff}, 0x00831a69*23/1:u8{=0,1,2,3,5,8,13,21,22,0x41,0x82}, 0x007c2e75:u8{=0,1}, 0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
