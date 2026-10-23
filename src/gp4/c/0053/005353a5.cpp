#include <gp4/gp4.h>
#include <gp4/flags.h>

// Starts a session screen: unless the mode dword [0x007ab4b4] is 1 with [0x007ab1a0] clear and the check
// 0x00535748 reports a failure (CF set, the routine returns at once), it runs 0x005ae9a0 and 0x0052f6fa, reads
// QueryPerformanceCounter (thunk 0x005a48be, ebx/ecx/edx saved around it) into [0x00838c64]/[0x00838c68] and
// stores the 15-bit seed ((lo ^ hi) ^ ((lo ^ hi) >> 16)) + [0x0081e5bc] in the word [0x007aafd6]. Then
// 0x0053577b, 0x0054b885, 0x0054b8ac and 0x0053541d run; a carry from 0x0053541d or from 0x005356b2 ends the
// routine with that carry, otherwise it returns with CF clear (clc). One register block is threaded through every
// call; the flags after the seed are those of its last `and`.
// FUNCTION: GP4 0x005353a5
void __cdecl FUN_005353a5(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t mode = GP4_GLOBAL(uint32_t, 0x007ab4b4);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(mode, 1u));
    bool run = true;
    if (mode == 1u) {
        const uint8_t busy = GP4_GLOBAL(uint8_t, 0x007ab1a0);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(busy, 0u));
        if (busy == 0u) {
            gp4::call_regs(0x00535748, c);
            if ((c.eflags & gp4::flags::CF) != 0u) {
                run = false;
            }
        }
    }
    if (run) {
        gp4::call_regs(0x005ae9a0, c);
        gp4::call_regs(0x0052f6fa, c);

        const uint32_t ebx0 = c.ebx;
        const uint32_t ecx0 = c.ecx;
        const uint32_t edx0 = c.edx;
        const uint32_t counterArgs[1] = {0x00838c64u};
        gp4::call_regs_stdcall(0x005a48be, c, counterArgs);
        c.ebx = ebx0;
        c.ecx = ecx0;
        c.edx = edx0;

        uint32_t mix = GP4_GLOBAL(uint32_t, 0x00838c64) ^ GP4_GLOBAL(uint32_t, 0x00838c68);
        c.eax = mix >> 16;
        mix ^= c.eax;
        mix += GP4_GLOBAL(uint32_t, 0x0081e5bc);
        mix &= 0x7fffu;
        c.ebx = mix;
        GP4_GLOBAL(uint16_t, 0x007aafd6) = static_cast<uint16_t>(mix);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(mix));

        gp4::call_regs(0x0053577b, c);
        gp4::call_regs(0x0054b885, c);
        gp4::call_regs(0x0054b8ac, c);
        gp4::call_regs(0x0053541d, c);
        if ((c.eflags & gp4::flags::CF) == 0u) {
            gp4::call_regs(0x005356b2, c);
            if ((c.eflags & gp4::flags::CF) == 0u) {
                c.eflags &= ~static_cast<uint32_t>(gp4::flags::CF);
            }
        }
    }
    *r = c;
}
GP4_IMPL(0x005353a5, FUN_005353a5, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_0054eaf7+links_0054eaf7+tail_0054eb10+case_0054fd4d+anim_0052822a+cells_00527eae+surfcopy_00549d55+frame_0082fd70+list_00549db9+pool_00549db9+pool_005389b9; gfields={0x007ab4b4:u32{=0,1,2}, 0x007ab1a0:u8{=0,1}, 0x00a562e9:u8{=0,1}, 0x0082fcc0:u32{=0,1,0xffffffff}, 0x0082fcc8:u32[0..7], 0x0082fccc:u32[0..7], 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x007aafd3:u8{=0,0xff}, 0x007a93ce:u16{=0,1,2}, 0x007a93cc:u16{=0,1,2}, 0x007ab4cc*12/1:u8{=0x30,0x31,0x39,0x20,0x2c,0x41,0,0x2f,0x3a,0x7a}, 0x00828ec0:u32{=0xffffffff,0,1}, 0x00828ec8:u32[0..0x3ff], 0x00828ecc:u32[0..0x3ff]}; emu=skip:win32 PeekMessageA")
