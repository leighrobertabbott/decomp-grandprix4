#include <gp4/gp4.h>

// Question message box (stdcall, two stack arguments: text and caption): switches the cursor on (0x0050a1a0), shows
// MessageBoxExA(main window [0x00b1c7f0], text, caption, 0x35, LANG_ENGLISH 9) through the import thunk 0x005a4960
// and restores the cursor (0x0050a230). The hand-written caller 0x0053783e reads edx afterwards, so the register
// block is threaded through the three callees; eax is the cursor state 0x0050a230 returns.
// FUNCTION: GP4 0x0054c27d
void __cdecl FUN_0054c27d(gp4::Regs* r, uint32_t arg0, uint32_t arg1) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    gp4::call_regs(0x0050a1a0, c);
    const uint32_t args[5] = {GP4_GLOBAL(uint32_t, 0x00b1c7f0), arg0, arg1, 0x35u, 9u};
    gp4::call_regs_stdcall(0x005a4960, c, args);
    gp4::call_regs(0x0050a230, c);
    *r = c;
}
GP4_IMPL(0x0054c27d, FUN_0054c27d, "regs(arg0:ptr[0x40]:u8{=0x41,0x42,0x20,0}, arg1:ptr[0x40]:u8{=0x43,0x44,0x20,0}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); pop=8; globals=fuzz:i32; gfields={0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}")
