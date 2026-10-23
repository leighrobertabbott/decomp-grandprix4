#include <gp4/gp4.h>

// Warning message box: switches the cursor on (0x0050a1a0), shows MessageBoxExA(main window [0x00b1c7f0], text,
// caption, MB_ICONEXCLAMATION 0x30, LANG_ENGLISH 9) through the import thunk 0x005a4960 and restores the cursor
// (0x0050a230), whose result (the cursor state) is returned.
// FUNCTION: GP4 0x0054c257
int __stdcall GP_MessageBoxWarn(const char* text, const char* caption) {
    gp4::cdecl_<0x0050a1a0, int>();
    gp4::stdcall_<0x005a4960, int>(GP4_GLOBAL(uint32_t, 0x00b1c7f0), text, caption, 0x30, 9);
    return gp4::cdecl_<0x0050a230, int>();
}
GP4_IMPL(0x0054c257, GP_MessageBoxWarn, "stdcall(ptr[0x40]:u8{=0x41,0x42,0x20,0}, ptr[0x40]:u8{=0x43,0x44,0x20,0}) -> i32; globals=fuzz:i32; gfields={0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}")
