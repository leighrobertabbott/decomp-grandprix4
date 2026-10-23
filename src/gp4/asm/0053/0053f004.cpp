#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item handler selected by the command in edx (esi = the item); sibling of 0x005393c7. Command 2 redraws
// the menu (0x0053d4f9, esi kept), sets the colours (0x00531af4 with 0, 0x0054cc96 with 0x7fff), clears bit 1 of
// the byte [0x0082fd6a] and hands the item's words +4, +6, +8, +0xa (ebx, eax, ebp, ecx), the string target [+0xe]
// (edi) and the byte +0x26 (dh) to the text-output set-up 0x005338ec (esi kept). When the byte [0x00828105] is
// then nonzero it runs 0x0053f087, and finally it replaces bit 7 of the item flags (+0x1f) by bit 6. Commands 5
// and 6 clear the dword [0x0082fd88]; command 1 and the others do nothing. edx comes back 0 for every command;
// the flags are those of the last writer on the path taken.
// FUNCTION: GP4 0x0053f004
void __cdecl FUN_0053f004(gp4::Regs* r) {
    const uint32_t command = r->edx;

    if (command == 2u) {
        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.st_xin_mask = 0;
        c.st_xout_mask = 0;
        c.eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(command, 2u));

        const uint32_t item = c.esi;
        gp4::call_regs(0x0053d4f9, c);
        c.esi = item;
        c.eax = 0u;
        gp4::call_regs(0x00531af4, c);
        c.eax = 0x7fffu;
        gp4::call_regs(0x0054cc96, c);

        const uint32_t record = c.esi;
        c.ebx = GP4_FIELD(uint16_t, record, 4);
        c.eax = GP4_FIELD(uint16_t, record, 6);
        c.ebp = GP4_FIELD(uint16_t, record, 8);
        c.ecx = GP4_FIELD(uint16_t, record, 0xa);
        c.edx = (c.edx & 0xffff00ffu) | (static_cast<uint32_t>(GP4_FIELD(uint8_t, record, 0x26)) << 8);
        c.edi = GP4_FIELD(uint32_t, record, 0xe);
        const uint8_t mask = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0082fd6a) & 0xfdu);
        GP4_GLOBAL(uint8_t, 0x0082fd6a) = mask;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(mask));
        gp4::call_regs(0x005338ec, c);

        c.esi = record;
        const uint32_t pending = GP4_GLOBAL(uint8_t, 0x00828105);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(pending, 0u));
        if (pending != 0u) {
            gp4::call_regs(0x0053f087, c);
        }

        const uint8_t flags = static_cast<uint8_t>((GP4_FIELD(uint8_t, c.esi, 0x1f) & 0x7fu) | 0x40u);
        GP4_FIELD(uint8_t, c.esi, 0x1f) = flags;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(flags));
        c.edx = 0u;
        *r = c;
        return;
    }

    uint32_t arith;
    if (command == 1u) {
        arith = gp4::flags::sub32(command, 1u);
    } else if (command == 5u) {
        arith = gp4::flags::sub32(command, 5u);
        GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
    } else {
        arith = gp4::flags::sub32(command, 6u);
        if (command == 6u) {
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        }
    }
    r->eflags = gp4::flags::merge(r->eflags, arith);
    r->edx = 0u;
}
GP4_IMPL(0x0053f004, FUN_0053f004, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32{=1,2,2,2,5,6,0,7}, ebp:u32, edi:u32, esi:ptr[0x40]:{4:u16, 6:u16, 8:u16, 0xa:u16, 0xc:u8, 0xe:ptr[0x120]:bytes, 0x26:u8[1..255]}) -> (eax, ebx, ecx, edx, ebp, edi, esi, cf, pf, af, zf, sf, of); globals=layout=surf_0054a12a+list_00549db9+pend_0054ef46+pool_00538a24+tip_0054ee4f+pool_005389b9+script_all_00835846+textout_0054d211+box_0054efa4+lower_00833e18+name_0082471a+mode_007aafd3+anim_005282fb+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+pool_00549db9+menu_0084300a+state_0053d9a6+span_00533dc5+font_005339ed+chars_00828108+keys_00533ae7; gfields={0x00aa2d38:u32{=0}, 0x007ab020:u8{=0}, 0x007aafd3:u8{=0,1}, 0x0081e4fc:u8{=1}, 0x0083055f:u8{=0}, 0x0082fd34:ptr[0x30]:{0:nptr[0x30]:{0xc:u8, 0xe:u32, 0x16:u32{=0x52bca4,0x52bca5,0x54e232,0x531b2e}, 0x1e:u8{0,0x10,0x11,0x30}, 0x1f:u8{0,0x40,0x40,0x80,0xff}, 0x26:ptr[16]:{4:u32{0,1,5,0xfffffffc,0x7fffffff,0x80000000}}}, 0x20:u32{=0x52bca4,0x52bca5,0x54e232,0x531b2e}}}; emu=skip:win32 PeekMessageA")
