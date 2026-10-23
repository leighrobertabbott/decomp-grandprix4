#include <gp4/gp4.h>
#include <gp4/d3d8.h>

typedef void* (__stdcall* LoadCursorA_t)(uint32_t instance, uint32_t name);
typedef void* (__stdcall* SetCursor_t)(void* cursor);
typedef int (__stdcall* ShowCursor_t)(int show);

static __declspec(noinline) int ShowCursorStep() {
    return GP4_IAT(ShowCursor_t, 0x005f0320)(1);
}

// Shows the mouse cursor: calls IDirect3DDevice8::ShowCursor on the device at 0x00a6c0fc (when set; TRUE
// only when 0x00abc148 is nonzero and the windowed flag 0x00a6fe68 is zero), loads the standard arrow
// (IDC_ARROW = 0x7f00) from the instance 0x00b1c888 and makes it the cursor, calls user32 ShowCursor(TRUE)
// until the display counter is no longer negative, restores the cursor saved at 0x00b2cf04 (when set) and
// sets the "cursor shown" flag 0x00b2cefc. Returns whether that flag was set on entry (al).
// FUNCTION: GP4 0x0050a1a0
uint8_t __cdecl FUN_0050a1a0() {
    const bool wasShown = GP4_GLOBAL(uint32_t, 0x00b2cefc) != 0;
    IDirect3DDevice8* device = GP4_GLOBAL(IDirect3DDevice8*, 0x00a6c0fc);
    if (device != 0) {
        if (GP4_GLOBAL(uint32_t, 0x00abc148) != 0 && GP4_GLOBAL(uint32_t, 0x00a6fe68) == 0) {
            device->ShowCursor(1);
        } else {
            device->ShowCursor(0);
        }
    }
    void* arrow = GP4_IAT(LoadCursorA_t, 0x005f0350)(GP4_GLOBAL(uint32_t, 0x00b1c888), 0x7f00);
    GP4_IAT(SetCursor_t, 0x005f0354)(arrow);
    int count;
    do {
        count = ShowCursorStep();
    } while (count < 0);
    void* saved = GP4_GLOBAL(void*, 0x00b2cf04);
    if (saved != 0) {
        GP4_IAT(SetCursor_t, 0x005f0354)(saved);
    }
    GP4_GLOBAL(uint32_t, 0x00b2cefc) = 1;
    return wasShown ? 1 : 0;
}
GP4_IMPL(0x0050a1a0, FUN_0050a1a0, "cdecl() -> u8; gfields={0x00a6c0fc:nptr[16]:com=IDirect3DDevice8, 0x00abc148:u32{=0,1}, 0x00a6fe68:u32{=0,1}, 0x00b1c888:u32{=0,0x400000}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}")
