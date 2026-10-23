#include <gp4/gp4.h>

// `mov esi, 0x00833997 ; call 0x0053c8c8 ; ret`: tail wrapper. esi = the screen record at 0x00833997
// goes to the front-end dialog/wait 0x0053c8c8 (a message box through 0x00536920, or the screen runner
// when the menu flag [0x00a562e9] is set, which polls 0x0053d350 and reaches PeekMessageA). Registers
// and flags come back as the callee leaves them.
// FUNCTION: GP4 0x0054c159
void __cdecl FUN_0054c159(gp4::Regs* r) {
    r->esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(uint8_t, 0x00833997)));
    gp4::call_regs(0x0053c8c8, *r);
}
GP4_IMPL(0x0054c159, FUN_0054c159, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x0083399b:u32{=0xffffffff,0,1}, 0x008339a3:u32[0..0x3ff], 0x008339a7:u32[0..0x3ff], 0x00a562e9:u8{=0,1}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
