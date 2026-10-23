#include <gp4/gp4.h>
#include <gp4/flags.h>

// File-check retry loop: 0x00527d03 (`stc`) reports failure, so the open-file probe 0x00527d63 and the store of 0xff to
// the byte 0x0081cd90 are skipped. On failure the open handle is closed (0x0053646a) and the retry handler 0x00527f12
// runs (CF set = give up); a clear carry restarts the loop. The handle is closed once more before returning.
// Registers and flags come back as the last callee leaves them.
// FUNCTION: GP4 0x00527cd9
void __cdecl FUN_00527cd9(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    for (;;) {
        gp4::call_regs(0x00527d03, c);
        if ((c.eflags & gp4::CF) == 0u) {
            gp4::call_regs(0x00527d63, c);
            if ((c.eflags & gp4::CF) == 0u) {
                GP4_GLOBAL(uint8_t, 0x0081cd90) = 0xffu;
            }
        }
        if ((c.eflags & gp4::CF) == 0u) {
            break;
        }
        gp4::call_regs(0x0053646a, c);
        gp4::call_regs(0x00527f12, c);
        if ((c.eflags & gp4::CF) != 0u) {
            break;
        }
    }
    gp4::call_regs(0x0053646a, c);
    *r = c;
}
GP4_IMPL(0x00527cd9, FUN_00527cd9, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846; gfields={0x00a562e9:u8{=0}, 0x0081ea40:u32{=0,0,0,1}, 0x008339ae:u8{0,1,2,3}}; emu=skip:win32 PeekMessageA")
