#include <gp4/gp4.h>
#include <gp4/flags.h>

// Forces the link-down state (the byte [0x007aafd3] = 0, [0x007aafd8] = 0xff) and runs the dialog/screen
// routine 0x0053c8c8 on the static record esi = 0x008331ac. Registers and flags come back from that routine.
// FUNCTION: GP4 0x0054a3ba
void __cdecl FUN_0054a3ba(gp4::Regs* r) {
    GP4_GLOBAL(uint8_t, 0x007aafd3) = 0u;
    GP4_GLOBAL(uint8_t, 0x007aafd8) = 0xffu;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(uint8_t, 0x008331ac)));
    gp4::call_regs(0x0053c8c8, c);
    *r = c;
}
GP4_IMPL(0x0054a3ba, FUN_0054a3ba, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x008331b0:u32{=0xffffffff,0,1}, 0x008331b8:u32[0..0x3ff], 0x008331bc:u32[0..0x3ff], 0x00a562e9:u8{=0,1}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
