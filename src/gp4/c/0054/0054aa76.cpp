#include <gp4/gp4.h>
#include <gp4/flags.h>

// Link-state message screen: the state is prepared (0x0053c374, the selector byte [0x007ab1a0] cleared,
// 0x0054ac8b with al = 9, 0x0054a2c3), the depth byte [0x0082fd6c] is incremented around the redraw
// 0x0054eb70, the message record at 0x008331d4 is shown with 0x0053c8c8, and the state is restored
// (0x0053c374, the depth byte decremented, 0x0054eb70). One register block is threaded through every call;
// inc/dec leave CF alone. Registers and flags come back as the last callee leaves them.
// FUNCTION: GP4 0x0054aa76
void __cdecl FUN_0054aa76(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0053c374, c);
    GP4_GLOBAL(uint8_t, 0x007ab1a0) = 0u;
    c.eax = (c.eax & 0xffffff00u) | 9u;
    gp4::call_regs(0x0054ac8b, c);
    gp4::call_regs(0x0054a2c3, c);

    const uint32_t before = GP4_GLOBAL(uint8_t, 0x0082fd6c);
    c.eflags = gp4::flags::merge(c.eflags, (gp4::flags::add(before, 1u, 8) & ~gp4::flags::CF) | (c.eflags & gp4::flags::CF));
    GP4_GLOBAL(uint8_t, 0x0082fd6c) = static_cast<uint8_t>(before + 1u);
    gp4::call_regs(0x0054eb70, c);

    c.esi = 0x008331d4u;
    gp4::call_regs(0x0053c8c8, c);
    gp4::call_regs(0x0053c374, c);

    const uint32_t depth = GP4_GLOBAL(uint8_t, 0x0082fd6c);
    c.eflags = gp4::flags::merge(c.eflags, (gp4::flags::sub(depth, 1u, 8) & ~gp4::flags::CF) | (c.eflags & gp4::flags::CF));
    GP4_GLOBAL(uint8_t, 0x0082fd6c) = static_cast<uint8_t>(depth - 1u);
    gp4::call_regs(0x0054eb70, c);
    *r = c;
}
GP4_IMPL(0x0054aa76, FUN_0054aa76, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3; gfields={0x008331d8:i32{=-1,0}, 0x008331e0:u32[0..0x3ff], 0x008331e4:u32[0..0x3ff], 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00a562e9:u8{=0}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
