#include <gp4/gp4.h>

// Tail wrapper: `call 0x0052ab5a ; ret`. The callee builds a text line at 0x00823200 from the script
// ids (0x2bb..0x2cd, 0xb90 + ([0x007a943c] & 0x3f)) and the words 0x007ad89e/a0/a2, then waits for a key
// through 0x0053c8af, which polls 0x0053d350; that poll reaches the message pump 0x00509b50 (via
// 0x0054a2c3) and so PeekMessageA. Registers and flags come straight back from it.
// FUNCTION: GP4 0x00532373
void __cdecl FUN_00532373(gp4::Regs* r) {
    gp4::call_regs(0x0052ab5a, *r);
}
GP4_IMPL(0x00532373, FUN_00532373, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=script_0054d798+case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x007ad89e:u16{=0,1,2,3,4,4,4}, 0x007ad8a0:u16{=0,1,2}, 0x007ad8a2:u16{=0,50,100,100}, 0x007a943c:u8{=0x16,0x1b,0x2b,0x56,0xd6}, 0x00836332*19/4:ptr[0x40]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}}; emu=skip:win32 PeekMessageA")
