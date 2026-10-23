#include <gp4/gp4.h>
#include <gp4/flags.h>

// Kept out of line: MSVC otherwise merges the two calls of the if/else below into one call with a
// selected address, hiding both callees from the shape audit.
static __declspec(noinline) void run_00541e8a(gp4::Regs& c) { gp4::call_regs(0x00541e8a, c); }
static __declspec(noinline) void run_0054e615(gp4::Regs& c) { gp4::call_regs(0x0054e615, c); }

// Branches on the byte 0x007ad869 (the hardware-renderer byte): zero runs the wait loop 0x00541e8a, which
// takes esi and polls the message pump; nonzero runs 0x0054e615 (the performance-counter stamp). Registers
// and flags come back as the chosen callee leaves them.
// FUNCTION: GP4 0x00532d17
void __cdecl FUN_00532d17(gp4::Regs* r) {
    const uint32_t flag = GP4_GLOBAL(uint8_t, 0x007ad869);
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(flag, 0u));
    if (flag == 0u) {
        run_00541e8a(c);
    } else {
        run_0054e615(c);
    }
    *r = c;
}
GP4_IMPL(0x00532d17, FUN_00532d17, "regs(eax:u32, ebx:u32, esi:ptr[0x304]:bytes) -> (eax, ebx, ecx, edx, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_00541f51+timer_00838c4c; gfields={0x007a9784:u32{=0,1,2,3}, 0x007ad869:u8{=0,1}}; emu=skip:win32 PeekMessageA")
