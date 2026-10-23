#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sibling of 0x00528aad (same mode dispatch on edx, esi = the menu item record). Mode 1 clears bit 7 of the
// record byte +0x1f, loads the item value with 0x00539944 and sets bit 7 again when its bit 7 equals the dword
// at +0x26. Mode 2, when bit 7 of the byte [0x0081d1fb] differs from the dword at +0x26, stores
// ([0x0081d1fb] & 0x7f) | +0x26 with 0x00539a13, redraws with 0x00529ad4, 0x00527f81 and 0x0053cd0f, runs
// 0x00549d12 and finally 0x00503460 inside pushal/popal (registers restored, the flags stay the callee's).
// Modes 5 and 6 clear [0x0082fd88]; any other mode does nothing. edx is returned as 0; the other registers
// and the flags are those of the last instruction executed on the path taken.
// FUNCTION: GP4 0x00529a57
void __cdecl FUN_00529a57(gp4::Regs* r) {
    const uint32_t mode = r->edx;
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    if (mode == 1u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(mode, 1u));
        uint8_t bits = static_cast<uint8_t>(GP4_FIELD(uint8_t, c.esi, 0x1f) & 0x7fu);
        GP4_FIELD(uint8_t, c.esi, 0x1f) = bits;
        gp4::call_regs(0x00539944, c);
        c.eax = c.eax & 0x80u;
        const uint32_t cell = GP4_FIELD(uint32_t, c.esi, 0x26);
        uint32_t flags = gp4::flags::sub32(c.eax, cell);
        if (c.eax == cell) {
            bits = static_cast<uint8_t>(GP4_FIELD(uint8_t, c.esi, 0x1f) | 0x80u);
            GP4_FIELD(uint8_t, c.esi, 0x1f) = bits;
            flags = gp4::flags::logic8(bits);
        }
        c.eflags = gp4::flags::merge(c.eflags, flags);
    } else if (mode == 2u) {
        c.eax = GP4_GLOBAL(uint8_t, 0x0081d1fb) & 0x80u;
        const uint32_t cell = GP4_FIELD(uint32_t, c.esi, 0x26);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, cell));
        if (c.eax != cell) {
            c.eax = (GP4_GLOBAL(uint8_t, 0x0081d1fb) & 0x7fu) | cell;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
            gp4::call_regs(0x00539a13, c);
            gp4::call_regs(0x00529ad4, c);
            gp4::call_regs(0x00527f81, c);
            gp4::call_regs(0x0053cd0f, c);
            gp4::call_regs(0x00549d12, c);
            const gp4::Regs saved = c;
            gp4::call_regs(0x00503460, c);
            const uint32_t flags = c.eflags;
            c = saved;
            c.eflags = flags;
        }
    } else if (mode == 5u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(mode, 5u));
        GP4_GLOBAL(uint32_t, 0x0082fd88) = 0;
    } else {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(mode, 6u));
        if (mode == 6u) {
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0;
        }
    }

    c.edx = 0;
    *r = c;
}
GP4_IMPL(0x00529a57, FUN_00529a57, "regs(eax:u32, ebx:ptr[8]:u32{=0,1}, ecx:u32, edx:u32{0,1,2,5,6,7}, esi:ptr[0x40]:{0xd:u8{=0,1,2,3}, 0x1f:u8, 0x26:u32{=0,0x80}}, edi:ptr[8]:bytes, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+vals_00529148+menu_0083f0aa; gfields={0x0081d1fb:u8{=0,0x80,0x7f,0xff}}; emu=skip:win32 PeekMessageA")
