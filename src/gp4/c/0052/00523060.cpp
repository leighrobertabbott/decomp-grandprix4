// lead v3 -> v4: replay-only budget replay_maxinsn=10000000 for the real states of c4+c5; generated cases keep the default budget
#include <gp4/gp4.h>
#include <gp4/flags.h>

// Session setup (0x0052339e calls it when the mode byte's top bit is clear): clears the session flag
// bytes/words and the car-list cursors ([0x00679d2c] = [0x00679d30] = the car list 0x0066fef0), then runs
// the subsystem initialisers in order - 0x0051d4e5, 0x00525270, 0x005142b4, 0x00441a4f, 0x0050c0fb,
// 0x0050ea5b, 0x00520497, 0x0051feef, 0x0052241f, 0x00522435, 0x00522cb0, Session_Start 0x004084e4,
// 0x0051fc67, 0x005263f3, 0x005204c0, 0x0051ffe2, 0x00520190, 0x00524ce7 - sets [0x00852d48] =
// [0x0066d814] + 0xdac, runs 0x005212a5 and 0x00520007, clears the bytes 0x006f2f64..66 and the slot
// index [0x00679b44], advances the save-slot ring with 0x00520ad0 and finally runs 0x004e4ee0 with
// al = [0x007c2ea9] between pushal/popal. The callees are hand-written routines whose registers flow
// from one to the next, so every register is the one the previous callee left; pushal/popal restores
// all of them at the end and only the flags of 0x004e4ee0 remain.
// Replay check: the captured c4 state must match bit-exactly (v3).
// FUNCTION: GP4 0x00523060
void __cdecl FUN_00523060(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint8_t, 0x007c2eae) = 0xffu;
    GP4_GLOBAL(uint8_t, 0x007c2ead) = 0u;
    GP4_GLOBAL(uint16_t, 0x007c2e70) = 0u;
    GP4_GLOBAL(uint8_t, 0x009e8570) = 0u;
    GP4_GLOBAL(uint32_t, 0x00a53ad0) = 0u;
    GP4_GLOBAL(uint8_t, 0x0066d8e9) = 0u;
    GP4_GLOBAL(uint8_t, 0x0066d8e5) = 0u;
    GP4_GLOBAL(uint8_t, 0x0066d8e4) = 0u;
    GP4_GLOBAL(uint32_t, 0x0066d840) = 0u;
    GP4_GLOBAL(uint8_t, 0x0066d8e6) = 0u;
    GP4_GLOBAL(uint8_t, 0x0066d8e7) = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fdd6) = 0u;
    GP4_GLOBAL(uint16_t, 0x0088f635) = 0u;
    GP4_GLOBAL(uint8_t, 0x007ad88e) = 0u;
    GP4_GLOBAL(uint32_t, 0x00954058) = 0u;
    GP4_GLOBAL(uint8_t, 0x00679b4e) = 0u;
    gp4::call_regs(0x0051d4e5, c);
    GP4_GLOBAL(uint32_t, 0x0066d820) = 0u;
    GP4_GLOBAL(uint32_t, 0x00679d30) = 0x0066fef0u;
    GP4_GLOBAL(uint32_t, 0x00679d2c) = 0x0066fef0u;
    GP4_GLOBAL(uint8_t, 0x0066d7a4) = 0u;
    GP4_GLOBAL(uint32_t, 0x00679bdc) = 0u;
    gp4::call_regs(0x00525270, c);
    gp4::call_regs(0x005142b4, c);
    gp4::call_regs(0x00441a4f, c);
    gp4::call_regs(0x0050c0fb, c);
    gp4::call_regs(0x0050ea5b, c);
    gp4::call_regs(0x00520497, c);
    gp4::call_regs(0x0051feef, c);
    gp4::call_regs(0x0052241f, c);
    gp4::call_regs(0x00522435, c);
    gp4::call_regs(0x00522cb0, c);
    gp4::call_regs(0x004084e4, c);
    gp4::call_regs(0x0051fc67, c);
    gp4::call_regs(0x005263f3, c);
    gp4::call_regs(0x005204c0, c);
    gp4::call_regs(0x0051ffe2, c);
    gp4::call_regs(0x00520190, c);
    gp4::call_regs(0x00524ce7, c);

    const uint32_t base = GP4_GLOBAL(uint32_t, 0x0066d814);
    GP4_GLOBAL(uint32_t, 0x00852d48) = base;
    GP4_GLOBAL(uint32_t, 0x00852d48) = base + 0xdacu;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(base, 0xdacu));

    gp4::call_regs(0x005212a5, c);
    gp4::call_regs(0x00520007, c);
    GP4_GLOBAL(uint8_t, 0x006f2f65) = 0u;
    GP4_GLOBAL(uint8_t, 0x006f2f64) = 0u;
    GP4_GLOBAL(uint8_t, 0x006f2f66) = 0u;
    GP4_GLOBAL(uint32_t, 0x00679b44) = 0u;
    gp4::call_regs(0x00520ad0, c);

    gp4::Regs saved = c;
    c.eax = (c.eax & 0xffffff00u) | GP4_GLOBAL(uint8_t, 0x007c2ea9);
    gp4::call_regs(0x004e4ee0, c);
    saved.eflags = gp4::flags::merge(saved.eflags, c.eflags);

    r->eax = saved.eax;
    r->ebx = saved.ebx;
    r->ecx = saved.ecx;
    r->edx = saved.edx;
    r->esi = saved.esi;
    r->edi = saved.edi;
    r->ebp = saved.ebp;
    r->eflags = saved.eflags;
}
GP4_IMPL(0x00523060, FUN_00523060, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); replay_maxinsn=10000000")
