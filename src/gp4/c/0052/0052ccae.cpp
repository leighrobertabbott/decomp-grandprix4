#include <gp4/gp4.h>
#include <gp4/flags.h>

// Frontend menu loop. Unless the link mode byte [0x007aafd3] is 0xff (or [0x007ab020] is not 0) the setup
// 0x0054ad66 runs first; then the screen state is prepared (0x0053873a, two text columns at x = 0xa / 0x1bd,
// y = 0x3c / 0x6e through 0x005280e2, and 0x0052d5e3). The loop shows the screen: the empty stub 0x00527f80
// (eax = 0x2e9), the item flags of the static list esi = 0x0083e782 (0x0053e4db, eax = 8 in link mode, else 0),
// 0x0052d20d, and the screen runner 0x0053c8af whose answer (al) picks the action: an answer below 2 ends the
// loop (0x0053873a closes the screen), otherwise the handler number min(al - 2, 5) is called through the table
// at 0x0052cd40 (ebx = the table entry address) and the loop starts again. One register block is threaded
// through every call; the flags are those of the last callee.
// FUNCTION: GP4 0x0052ccae
void __cdecl FUN_0052ccae(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    uint32_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode != 0xffu) {
        const uint32_t sel = GP4_GLOBAL(uint8_t, 0x007ab020);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(sel, 0u));
        if (sel == 0u) {
            gp4::call_regs(0x0054ad66, c);
        }
    }
    gp4::call_regs(0x0053873a, c);
    c.eax = 0xau;
    c.ecx = 0x3cu;
    gp4::call_regs(0x005280e2, c);
    c.eax = 0x1bdu;
    c.ecx = 0x6eu;
    gp4::call_regs(0x005280e2, c);
    gp4::call_regs(0x0052d5e3, c);

    for (;;) {
        c.eax = 0x2e9u;
        gp4::call_regs(0x00527f80, c);
        c.esi = 0x0083e782u;
        c.eax = 0u;
        mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
        if (mode == 0xffu) {
            c.eax = 8u;
        }
        gp4::call_regs(0x0053e4db, c);
        gp4::call_regs(0x0052d20d, c);
        gp4::call_regs(0x0053c8af, c);

        const uint32_t answer = c.eax & 0xffu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(answer, 2u));
        c.ebx = answer - 2u;
        if (static_cast<int32_t>(c.ebx) < 0) {
            break;
        }
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.ebx, 6u));
        if (c.ebx >= 6u) {
            c.ebx = 5u;
        }
        const uint32_t scaled = c.ebx << 2;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(scaled, 0x0052cd40u));
        c.ebx = scaled + 0x0052cd40u;
        gp4::call_regs(GP4_GLOBAL(uint32_t, c.ebx), c);
    }
    gp4::call_regs(0x0053873a, c);
    *r = c;
}
GP4_IMPL(0x0052ccae, FUN_0052ccae, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+menu_0084300a+mitems_0053ddbb+save_0053ddbb+script_all_00835846+mode_007aafd3; gfields={0x007ab020:u8{0,1}}; emu=skip:win32 PeekMessageA")
