#include <gp4/gp4.h>
#include <gp4/flags.h>

// Confirmation loop: shows the screen record 0x0084ca00 (text 0x314) with 0x0053c8af and returns its
// result unless that is 5. For a 5 it shows the question record 0x00827fe0 (text 0x2f9) with 0x0053c8c8:
// answer 0 runs 0x00513c83 and, when the byte [0x00824566] is zero, returns 5 (otherwise the screen is
// shown again); answer 1 returns 5; any other answer shows the screen again. The result is in eax;
// registers and flags thread through the callees.
// FUNCTION: GP4 0x00533216
void __cdecl FUN_00533216(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    for (;;) {
        c.eax = 0x314u;
        gp4::call_regs(0x00527f80, c);
        c.esi = 0x0084ca00u;
        gp4::call_regs(0x0053c8af, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 5u));
        if (c.eax != 5u) {
            break;
        }
        c.eax = 0x2f9u;
        gp4::call_regs(0x00527f80, c);
        c.esi = 0x00827fe0u;
        gp4::call_regs(0x0053c8c8, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 3u));
        if (!(c.eax < 3u)) {
            c.eax = 2u;
        }
        c.eax <<= 2;
        const uint32_t index = c.eax >> 2;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, 0x00533258u));
        c.eax += 0x00533258u;
        if (index == 0u) {
            gp4::call_regs(0x00513c83, c);
            const uint8_t again = GP4_GLOBAL(uint8_t, 0x00824566);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(again, 0u));
            if (again != 0u) {
                continue;
            }
            c.eax = 5u;
            break;
        }
        if (index == 1u) {
            c.eax = 5u;
            break;
        }
    }
    *r = c;
}
GP4_IMPL(0x00533216, FUN_00533216, "regs(ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x00a562e9:u8{=0,1}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x00835846*0x410/4:ptr[64]:layout=msgtxt_00536920, 0x00827fe4:u32{=0xffffffff,0,1}, 0x00827fec*2/4:u32[0..0x3ff], 0x00824566:u8{=0,1}}; emu=skip:win32 PeekMessageA")
