#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item handler selected by the command in edx (esi = the item). Only command 2 does anything: it redraws the
// menu (0x0053d4f9), sets colours (0x00531af4 with 0x3e0, 0x0054cc96 with 0x7fff), then hands the item's words +4, +6,
// +8, +0xa (ebx, eax, ebp, ecx), the string target [+0xe] (edi) and the byte +0x26 (dh) to 0x00533875, and finally
// replaces bit 7 of the item flags (+0x1f) by bit 6. edx comes back 0; every other command returns with the flags of
// `cmp edx, 2`. The registers and flags are what the last callee on the path leaves.
// FUNCTION: GP4 0x0052f36a
void __cdecl FUN_0052f36a(gp4::Regs* r) {
    const uint32_t command = r->edx;
    const uint32_t item = r->esi;

    if (command != 2u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(command, 2u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.esi = item;
    gp4::call_regs(0x0053d4f9, c);
    c.esi = item;
    c.eax = 0x3e0u;
    gp4::call_regs(0x00531af4, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    c.ebx = GP4_FIELD(uint16_t, item, 4);
    c.eax = GP4_FIELD(uint16_t, item, 6);
    c.ebp = GP4_FIELD(uint16_t, item, 8);
    c.ecx = GP4_FIELD(uint16_t, item, 10);
    c.edx = (c.edx & 0xffff00ffu) | (static_cast<uint32_t>(GP4_FIELD(uint8_t, item, 0x26)) << 8);
    c.edi = GP4_FIELD(uint32_t, item, 0xe);
    gp4::call_regs(0x00533875, c);

    const uint8_t flags = static_cast<uint8_t>((GP4_FIELD(uint8_t, item, 0x1f) & 0x7fu) | 0x40u);
    GP4_FIELD(uint8_t, item, 0x1f) = flags;
    c.esi = item;
    c.edx = 0u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(flags));
    *r = c;
}
GP4_IMPL(0x0052f36a, FUN_0052f36a, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32{=2,2,2,0,1,3}, ebp:u32, edi:u32, esi:ptr[0x40]:{4:u16, 6:u16, 8:u16, 0xa:u16, 0xc:u8, 0xe:ptr[0x100]:bytes, 0x26:u8[1..255]}) -> (eax, ebx, ecx, edx, ebp, edi, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=surf_0054a12a+list_00549db9+pend_0054ef46+pool_00538a24+tip_0054ee4f+pool_005389b9+script_all_00835846+textout_0054d211+box_0054efa4+lower_00833e18+name_0082471a; gfields={0x00aa2d38:u32{=0}, 0x007ab020:u8{=0}, 0x007aafd3:u8{=0,1}, 0x0081e4fc:u8{=1}, 0x0082fd34:ptr[0x30]:{0:nptr[0x30]:{0xc:u8, 0xe:u32, 0x16:u32{=0x52bca4,0x52bca5,0x54e232,0x531b2e}, 0x1e:u8{0,0x10,0x11,0x30}, 0x1f:u8{0,0x40,0x40,0x80,0xff}, 0x26:ptr[16]:{4:u32{0,1,5,0xfffffffc,0x7fffffff,0x80000000}}, 0:nptr[0x30]:{0xc:u8, 0xe:u32, 0x16:u32{=0x52bca4,0x52bca5,0x54e232,0x531b2e}, 0x1e:u8{0,0x10,0x11,0x30}, 0x1f:u8{0,0x40,0x40,0x80,0xff}, 0x26:ptr[16]:{4:u32{0,1,5,0xfffffffc,0x7fffffff,0x80000000}}, 0:nptr[0x30]:{0xc:u8, 0xe:u32, 0x16:u32{=0x52bca4,0x52bca5,0x54e232,0x531b2e}, 0x1e:u8{0,0x10,0x11,0x30}, 0x1f:u8{0,0x40,0x40,0x80,0xff}, 0x26:ptr[16]:{4:u32{0,1,5,0xfffffffc,0x7fffffff,0x80000000}}}}}, 0x20:u32{=0x52bca4,0x52bca5,0x54e232,0x531b2e}}}; emu=skip:win32 PeekMessageA")
