#include <gp4/gp4.h>

// Game close-down helper: runs the memory block release pass 0x00537901 and, when the byte [0x0081e5d8]
// is 0xff, selects the drive/directory with 0x005367b9 (al = 1) and deletes the temporary file
// "f1gptemp.tmp" (DeleteFileA through the thunk 0x005a4942, bracketed by push/pop of ebx, ecx, edx).
// FUNCTION: GP4 0x005374a7
void __cdecl FUN_005374a7() {
    gp4::Regs c = {};
    gp4::call_regs(0x00537901, c);
    if (GP4_GLOBAL(uint8_t, 0x0081e5d8) != 0xffu) {
        return;
    }
    gp4::Regs d = {};
    d.eax = 1u;
    gp4::call_regs(0x005367b9, d);
    gp4::stdcall_<0x005a4942, int>(GP4_ARRAY(const char, 0x008297a0));
}
GP4_IMPL(0x005374a7, FUN_005374a7, "cdecl() -> void; globals=fuzz:i32; gfields={0x0081e5d8:u8{=0xff,0xff,0}, 0x00829840*3/0x28:u32{=0,1,0xffffffff}, 0x008298b8:u32{=0xffffffff}, 0x0082984d*3/0x28:u8{=0,0x40,0x80,0xc0,0xff}, 0x00829850*3/0x28:u32{=0,1,2,5}, 0x00829854*3/0x28:ptr[0x40]:bytes}")
