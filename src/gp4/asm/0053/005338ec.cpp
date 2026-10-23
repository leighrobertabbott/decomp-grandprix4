#include <gp4/gp4.h>

// Sets up the text-output scratch globals for the routine at 0x0053393b: marks 0x0082fd44 busy (0xff), stores the
// byte at esi+0xc in 0x0082fd40, clears 0x0082fd46/47, points 0x00828108 at 0x0082810c and clears 0x008280f9, then
// runs 0x0053393b with the caller's registers (eax is saved and restored around the loads) and finally releases the
// busy marks (0x0082fd44 = 0, 0x0082fd46/47 = 0xff). Registers and flags come back from the callee.
// FUNCTION: GP4 0x005338ec
void __cdecl FUN_005338ec(gp4::Regs* r) {
    const uint8_t* esi = (const uint8_t*)r->esi;
    const uint32_t value = esi[0x0c];

    GP4_GLOBAL(uint8_t, 0x0082fd44) = 0xff;
    GP4_GLOBAL(uint32_t, 0x0082fd40) = value;
    GP4_GLOBAL(uint8_t, 0x0082fd46) = 0;
    GP4_GLOBAL(uint8_t, 0x0082fd47) = 0;
    GP4_GLOBAL(uint32_t, 0x00828108) = 0x0082810c;
    GP4_GLOBAL(uint32_t, 0x008280f9) = 0;

    gp4::call_regs(0x0053393b, *r);

    GP4_GLOBAL(uint8_t, 0x0082fd44) = 0;
    GP4_GLOBAL(uint8_t, 0x0082fd46) = 0xff;
    GP4_GLOBAL(uint8_t, 0x0082fd47) = 0xff;
}
GP4_IMPL(0x005338ec, FUN_005338ec, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32[0x100..0xffff], esi:ptr[0x40]:bytes, edi:ptr[0x120]:bytes, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=mode_007aafd3+anim_005282fb+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+list_00549db9+pool_00549db9+menu_0084300a+state_0053d9a6+span_00533dc5+font_005339ed+chars_00828108+keys_00533ae7")
