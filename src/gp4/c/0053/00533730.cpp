#include <gp4/gp4.h>

// Message "<text> <value> ticks.": after the state check 0x005134c4, the script text at 0x008280a0 is
// written to the shared buffer 0x00823300 (interpreter 0x0054d7c0, esi = text, edi = cursor), the
// dword [0x007a8df0] is formatted after it by 0x0054dad5 (bh = 0), the text " ticks." at 0x008280c1
// is appended and the message record at 0x008280c9 is shown with 0x0053c8c8. Registers and flags
// thread through the callees.
// FUNCTION: GP4 0x00533730
void __cdecl FUN_00533730(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x005134c4, c);
    c.edi = 0x00823300u;
    c.esi = 0x008280a0u;
    gp4::call_regs(0x0054d7c0, c);
    c.eax = GP4_GLOBAL(uint32_t, 0x007a8df0);
    c.ebx = c.ebx & 0xffff00ffu;
    gp4::call_regs(0x0054dad5, c);
    c.esi = 0x008280c1u;
    gp4::call_regs(0x0054d7c0, c);
    c.esi = 0x008280c9u;
    gp4::call_regs(0x0053c8c8, c);
    *r = c;
}
GP4_IMPL(0x00533730, FUN_00533730, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846+surfcopy_00549d55+items_0054d7c0; gfields={0x00a562e9:u8{=0}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x008280cd:u32{=0xffffffff,0,1}, 0x008280d5:u32[0..0x3ff], 0x008280d9:u32[0..0x3ff]}")
