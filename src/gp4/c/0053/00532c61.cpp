#include <gp4/gp4.h>
#include <gp4/flags.h>

// Removes the saved-game scratch file "f1gstate.tmp" when it exists and flags the result. The file name
// record is the string at 0x00826f1a, which becomes the current file record [0x00826d11]. The existence
// probe 0x0053657e reports a missing file in CF; when it exists (CF clear) the file is deleted through the
// DeleteFileA thunk 0x005a4942 (edx = the name, ebx/ecx/edx bracketed around the call, eax = its result).
// The flag byte [0x00827faf] is then cleared, the follow-up routine 0x0052f8b9 runs and, when it leaves
// CF clear, the flag byte is set to 0xff. Registers and flags thread through the callees; the exit flags
// are 0x0052f8b9's.
// FUNCTION: GP4 0x00532c61
void __cdecl FUN_00532c61(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint32_t, 0x00826d11) = 0x00826f1au;
    gp4::call_regs(0x0053657e, c);
    if ((c.eflags & gp4::flags::CF) == 0u) {
        c.edx = GP4_GLOBAL(uint32_t, 0x00826d11);
        c.eax = gp4::stdcall_<0x005a4942, uint32_t>(c.edx);
    }
    GP4_GLOBAL(uint8_t, 0x00827faf) = 0u;
    gp4::call_regs(0x0052f8b9, c);
    if ((c.eflags & gp4::flags::CF) == 0u) {
        GP4_GLOBAL(uint8_t, 0x00827faf) = 0xffu;
    }
    *r = c;
}
GP4_IMPL(0x00532c61, FUN_00532c61, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=surfcopy_00549d55+pool_005389b9+list_00549db9; gfields={0x00a562e9:u8{=0}, 0x0082fcc0:u32{=0,1,0xffffffff}, 0x0082fcc8:u32[0..7], 0x0082fccc:u32[0..7], 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x007aafd3:u8{=0,0xff,0xff}, 0x007ab1a0:u8{=0,0xff,0xff}}; emu=skip:win32 PeekMessageA")
