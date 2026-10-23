#include <gp4/gp4.h>
#include <gp4/flags.h>

// Datalog channel release: 0x00543873 finds the first of the 0x20-byte channel records (from 0x00830bb4)
// whose byte +9 has bit 7 set (CF set when there is none). With none, the prompt 0x0053c8c8 runs on the record
// 0x0083142b and that is all. Otherwise, unless byte +9 of the found record holds bit 4 or 6 (0x50), the prompt
// runs on the record 0x0083143f and a non-zero answer ends the routine. Then the channel is looked up again
// (0x00543873): the slots [0x008312cc] / [0x008312d0] that still name it are reset to -1 and the channel is
// released by 0x00538019 with its index in eax. One register block is threaded through the callees; the
// flags are those of the last flag writer.
// FUNCTION: GP4 0x005422a0
void __cdecl FUN_005422a0(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x00543873, c);
    if ((c.eflags & gp4::CF) != 0u) {
        c.esi = 0x0083142bu;
        gp4::call_regs(0x0053c8c8, c);
        *r = c;
        return;
    }

    const uint32_t record = c.eax * 0x20u + 0x00830bb4u;
    c.eax = record;
    const uint8_t mask = static_cast<uint8_t>(GP4_FIELD(uint8_t, record, 9) & 0x50u);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(mask));
    if (mask == 0u) {
        c.esi = 0x0083143fu;
        gp4::call_regs(0x0053c8c8, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        if (c.eax != 0u) {
            *r = c;
            return;
        }
    }

    gp4::call_regs(0x00543873, c);
    const uint32_t index = c.eax;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(index, GP4_GLOBAL(uint32_t, 0x008312cc)));
    if (index == GP4_GLOBAL(uint32_t, 0x008312cc)) {
        GP4_GLOBAL(uint32_t, 0x008312cc) = 0xffffffffu;
    }
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(index, GP4_GLOBAL(uint32_t, 0x008312d0)));
    if (index == GP4_GLOBAL(uint32_t, 0x008312d0)) {
        GP4_GLOBAL(uint32_t, 0x008312d0) = 0xffffffffu;
    }
    gp4::call_regs(0x00538019, c);
    *r = c;
}
GP4_IMPL(0x005422a0, FUN_005422a0, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=recs_005438a0+case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+fh_0081ea28+sort_00542224+sortkeys_005421e5+cur_00543942+dl_005420a8; gfields={0x00830bac:u32[0..40], 0x00830bb4*40/0x20:u32[0..3], 0x00830bb8*40/0x20:u32, 0x00830bbc*40/0x20:u32, 0x00830bc0*40/0x20:u32, 0x00830bc4*40/0x20:u32, 0x00830bc8*40/0x20:u32, 0x00830bcc*40/0x20:u32, 0x00830bd0*40/0x20:u32{=0,1,2,0x10,0x40,0x100}, 0x008312cc:u32{=0,1,2,0xffffffff}, 0x008312d0:u32{=0,1,2,0xffffffff}, 0x0083142f:u32{=0xffffffff,0,1}, 0x00831437:u32[0..0x3ff], 0x0083143b:u32[0..0x3ff], 0x00831443:u32{=0xffffffff,0,1}, 0x0083144b:u32[0..0x3ff], 0x0083144f:u32[0..0x3ff], 0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x00b1c8c8:u32{=1,2}, 0x006975cc:u32{=0x00a06000}, 0x0081ea2c:u8{=0,0xff}, 0x00829ba3:u8{=0,2}, 0x00829bc4:u32{=0,1,0xffffffff}, 0x00829bcc:u32[0..7], 0x00829bd0:u32[0..7]}")
