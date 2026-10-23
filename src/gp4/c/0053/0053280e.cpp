#include <gp4/gp4.h>
#include <gp4/flags.h>

// Runs the screen runner 0x0053c8af on the menu record 0x0084ac6e (after loading text 0x2ef through the
// bare 0x00527f80). A result other than 2 is returned as it is; a result of 2 shows the dialog record
// 0x00827e79 through 0x0053c8c8 and, unless that answers 1, runs the menu again. An answer of 1 makes the
// function return 2. Registers and flags thread through the callees; the flags are those of the last
// `cmp eax, 2` (result returned) or `cmp eax, 1` (answered 1).
// FUNCTION: GP4 0x0053280e
void __cdecl FUN_0053280e(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = 0x2efu;
    gp4::call_regs(0x00527f80, c);
    for (;;) {
        c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(uint8_t, 0x0084ac6e)));
        gp4::call_regs(0x0053c8af, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 2u));
        if (c.eax != 2u) {
            break;
        }
        c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(uint8_t, 0x00827e79)));
        gp4::call_regs(0x0053c8c8, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 1u));
        if (c.eax == 1u) {
            c.eax = 2u;
            break;
        }
    }
    *r = c;
}
GP4_IMPL(0x0053280e, FUN_0053280e, "regs(ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; emu=skip:win32 PeekMessageA; gfields={0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920}")
