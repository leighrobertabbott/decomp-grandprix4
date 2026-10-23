#include <gp4/gp4.h>

// pushal wrapper: copies the three dwords of the tables 0x00853f38 / 0x00853f44 / 0x00853f50 selected by the
// stack argument (an index 0..2) and the dword [0x007ad818] into the renderer parameter block at 0x00a69878
// and runs the renderer pass 0x00493aa0. pushal/popal keep every register, so the compiled caller sees no
// change in registers; the flags it leaves are the pass's and no caller reads them.
// FUNCTION: GP4 0x005105ad
void __stdcall FUN_005105ad(int32_t index) {
    GP4_GLOBAL(uint32_t, 0x00a69878) = GP4_ARRAY(uint32_t, 0x00853f38)[index];
    GP4_GLOBAL(uint32_t, 0x00a6987c) = GP4_ARRAY(uint32_t, 0x00853f44)[index];
    GP4_GLOBAL(uint32_t, 0x00a69880) = GP4_ARRAY(uint32_t, 0x00853f50)[index];
    GP4_GLOBAL(uint32_t, 0x00a69884) = GP4_GLOBAL(uint32_t, 0x007ad818);
    gp4::cdecl_<0x00493aa0, void>();
}
GP4_IMPL(0x005105ad, FUN_005105ad, "stdcall(i32[0..2]) -> void; globals=fuzz:i32; gfields={0x00645950:u32{=0xffffffff,0xffffffff,0}}; emu=skip:win32 GetAsyncKeyState")
