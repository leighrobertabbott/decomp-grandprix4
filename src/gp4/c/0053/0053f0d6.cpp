#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu runner. 0x0054acd3 answers in CF; with CF clear nothing else happens. Otherwise (eax = 0x30b,
// the empty routine 0x00527f80) it loops: 0x0053f3a7 refreshes the menu, the screen loop 0x0053c8af
// runs on the record at 0x00848042 and its result (7 for 8 or more) picks a handler through the
// table at 0x0053f10c: 2..6 call 0x0053f178, 0x0053f20b, 0x0053f265, 0x0053f2f1 and 0x0053f34c and
// loop again; 0 calls 0x0053f15c and the others (1, 7) just leave, both through 0x0054ad3c. eax holds
// the address of the table slot while a handler runs and the flags are those of the `add eax, 0x53f10c`
// before it; registers and flags otherwise thread through the callees.
// FUNCTION: GP4 0x0053f0d6
void __cdecl FUN_0053f0d6(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0054acd3, c);
    if ((c.eflags & gp4::flags::CF) == 0u) {
        *r = c;
        return;
    }

    c.eax = 0x30bu;
    gp4::call_regs(0x00527f80, c);
    for (;;) {
        gp4::call_regs(0x0053f3a7, c);
        c.esi = 0x00848042u;
        gp4::call_regs(0x0053c8af, c);

        const uint32_t selector = c.eax < 8u ? c.eax : 7u;
        const uint32_t scaled = selector << 2;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(scaled, 0x0053f10cu));
        c.eax = scaled + 0x0053f10cu;

        if (selector == 2u) {
            gp4::call_regs(0x0053f178, c);
        } else if (selector == 3u) {
            gp4::call_regs(0x0053f20b, c);
        } else if (selector == 4u) {
            gp4::call_regs(0x0053f265, c);
        } else if (selector == 5u) {
            gp4::call_regs(0x0053f2f1, c);
        } else if (selector == 6u) {
            gp4::call_regs(0x0053f34c, c);
        } else {
            if (selector == 0u) {
                gp4::call_regs(0x0053f15c, c);
            }
            gp4::call_regs(0x0054ad3c, c);
            break;
        }
    }
    *r = c;
}
GP4_IMPL(0x0053f0d6, FUN_0053f0d6, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=slots_007ab1a4+case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+state_0054b978+mode_007aafd3; gfields={0x007aafd3:u8{=0,1}}; emu=skip:win32 PeekMessageA")
