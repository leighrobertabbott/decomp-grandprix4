#include <gp4/gp4.h>
#include <gp4/flags.h>

// Front-end key-queue flush, skipped while the byte [0x0082fd6c] is nonzero (the flags are those of the
// `cmp byte [0x82fd6c], 0`). Otherwise [0x0082fd6d] = 1 around the menu redraw 0x0054a78b, the key queue
// 0x0053c374, the poll 0x0053c8af with esi = 0x0084aaf0 and the queue again; then [0x0082fd6d] = 0xff and
// 0x0054a78b once more. The registers and flags come back as the last callee leaves them.
// FUNCTION: GP4 0x0053d600
void __cdecl FUN_0053d600(gp4::Regs* r) {
    const uint8_t gate = GP4_GLOBAL(uint8_t, 0x0082fd6c);
    const uint32_t arith = gp4::flags::sub8(gate, 0u);
    if (gate != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, arith);
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    GP4_GLOBAL(uint8_t, 0x0082fd6d) = 1u;
    gp4::call_regs(0x0054a78b, c);
    gp4::call_regs(0x0053c374, c);
    c.esi = 0x0084aaf0u;
    gp4::call_regs(0x0053c8af, c);
    gp4::call_regs(0x0053c374, c);
    GP4_GLOBAL(uint8_t, 0x0082fd6d) = 0xffu;
    gp4::call_regs(0x0054a78b, c);
    *r = c;
}
GP4_IMPL(0x0053d600, FUN_0053d600, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); gfields={0x0082fd6c:u8{=0,0,1}}; emu=skip:win32 PeekMessageA")
