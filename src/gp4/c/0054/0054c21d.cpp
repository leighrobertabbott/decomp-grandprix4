#include <gp4/gp4.h>

// Warning message box from two string ids: switches the cursor on (0x0050a1a0), looks both ids up in the
// text table at 0x00835846 (0x0054d1ad turns an id in esi into its string pointer), shows
// MessageBoxExA(main window [0x00b1c7f0], text, caption, MB_ICONEXCLAMATION 0x30, LANG_ENGLISH 9) through the
// import thunk 0x005a4960 and restores the cursor (0x0050a230), whose result (the cursor state) is returned.
// FUNCTION: GP4 0x0054c21d
int __stdcall FUN_0054c21d(int textId, int captionId) {
    gp4::cdecl_<0x0050a1a0, int>();

    gp4::Regs text = {};
    text.esi = static_cast<uint32_t>(textId);
    gp4::call_regs(0x0054d1ad, text);

    gp4::Regs caption = {};
    caption.esi = static_cast<uint32_t>(captionId);
    gp4::call_regs(0x0054d1ad, caption);

    gp4::stdcall_<0x005a4960, int>(GP4_GLOBAL(uint32_t, 0x00b1c7f0), text.esi, caption.esi, 0x30, 9);
    return gp4::cdecl_<0x0050a230, int>();
}
GP4_IMPL(0x0054c21d, FUN_0054c21d, "stdcall(i32[0..0x3ff], i32[0..0x3ff]) -> i32; globals=fuzz:i32; gfields={0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920}")
