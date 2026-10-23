#include <gp4/gp4.h>
#include <gp4/flags.h>
#include <gp4/d3d8.h>

typedef int(__stdcall* ShowCursor_t)(int show);
typedef void*(__stdcall* SetCursor_t)(void* cursor);

static __declspec(noinline) int HideCursorStep() {
    return GP4_IAT(ShowCursor_t, 0x005f0320)(0);
}

// Hides the mouse cursor: calls IDirect3DDevice8::ShowCursor(FALSE) on the device at 0x00a6c0fc (when
// set), calls user32 ShowCursor(FALSE) until the display counter drops below zero, stores the previous
// cursor returned by SetCursor(NULL) at 0x00b2cf04 and clears the "cursor shown" flag 0x00b2cefc.
// al returns whether that flag was set (the upper bits of eax keep the SetCursor result). The
// hand-written callers read the flags (those of the last `test eax, eax` on the ShowCursor count) and
// edx afterwards; ecx and edx are caller-saved registers the import calls leave behind (0 in the
// oracle's model of the imports).
// FUNCTION: GP4 0x0050a230
void __cdecl FUN_0050a230(gp4::Regs* r) {
    const uint32_t shownFlag = GP4_GLOBAL(uint32_t, 0x00b2cefc);
    IDirect3DDevice8* device = GP4_GLOBAL(IDirect3DDevice8*, 0x00a6c0fc);
    if (device != 0) {
        device->ShowCursor(0);
    }
    int count;
    do {
        count = HideCursorStep();
    } while (count >= 0);
    const uint32_t previous = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_IAT(SetCursor_t, 0x005f0354)(0)));
    GP4_GLOBAL(uint32_t, 0x00b2cf04) = previous;
    GP4_GLOBAL(uint32_t, 0x00b2cefc) = 0;
    r->eax = (previous & 0xffffff00u) | (shownFlag != 0 ? 1u : 0u);
    r->ecx = 0;
    r->edx = 0;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(static_cast<uint32_t>(count)));
}
GP4_IMPL(0x0050a230, FUN_0050a230, "regs() -> (eax, ecx, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=d3ddev_00a6c0fc")
