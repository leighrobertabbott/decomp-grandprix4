#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item handler selected by the command in edx; only command 5 does anything. It runs the screen runner
// 0x0053c8af with esi = 0x0084ffe7 and, when that returns 0 in al, rebuilds the menu page: the bytes [0x0081d1d4]
// and [0x0081d1d6] are kept across 0x0052a090 / 0x0052a12d (which run with the flag byte [0x0081d1e8] set to 0xff)
// and put back, [0x0081d1e8] is cleared, 0x0052a1a0 and 0x00529408 refresh the page, the byte [0x0081e4fb] becomes
// 0xff and the dword [0x0082fd88] is cleared. edx comes back as it was; the other registers and the flags are what
// the last callee (or the compare of the command / of al) leaves.
// FUNCTION: GP4 0x00529928
void __cdecl FUN_00529928(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t command = c.edx;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(command, 5u));
    if (command == 5u) {
        c.esi = 0x0084ffe7u;
        gp4::call_regs(0x0053c8af, c);

        const uint8_t result = static_cast<uint8_t>(c.eax);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(result, 0u));
        if (result == 0u) {
            const uint8_t keep_lo = GP4_GLOBAL(uint8_t, 0x0081d1d4);
            const uint8_t keep_hi = GP4_GLOBAL(uint8_t, 0x0081d1d6);
            const uint32_t saved = (c.eax & 0xffff0000u) | (static_cast<uint32_t>(keep_hi) << 8) | keep_lo;
            c.eax = saved;

            GP4_GLOBAL(uint8_t, 0x0081d1e8) = 0xffu;
            gp4::call_regs(0x0052a090, c);
            gp4::call_regs(0x0052a12d, c);

            c.eax = saved;
            GP4_GLOBAL(uint8_t, 0x0081d1d4) = static_cast<uint8_t>(saved);
            GP4_GLOBAL(uint8_t, 0x0081d1d6) = static_cast<uint8_t>(saved >> 8);
            GP4_GLOBAL(uint8_t, 0x0081d1e8) = 0u;
            gp4::call_regs(0x0052a1a0, c);
            gp4::call_regs(0x00529408, c);
            GP4_GLOBAL(uint8_t, 0x0081e4fb) = 0xffu;
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        }
    }
    c.edx = command;
    *r = c;
}
GP4_IMPL(0x00529928, FUN_00529928, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32{=5,5,5,0,1,2,3,4,6,7}, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x0081d1d4:u8, 0x0081d1d6:u8}; emu=skip:win32 PeekMessageA")
