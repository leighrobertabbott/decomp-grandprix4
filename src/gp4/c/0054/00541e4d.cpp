#include <gp4/gp4.h>
#include <gp4/flags.h>

// Latch handler: stores -1 into the dword at 0x0082fd70 (0x0053e626). When the byte [0x007a9791] is
// 0xff and cx is non-zero it runs the polling loop 0x00541ed2 with eax = [0x007ab178]; when cx is zero
// it clears the 0x300-byte table at 0x007a9480 (`rep stosb`, al = 0), calls the pushal stub 0x00541e39
// and resets the latch byte to 0. One register block is threaded through the callees; otherwise the
// flags are those of `cmp byte [0x7a9791], 0xff` (the clear path leaves the `xor al, al` flags).
// FUNCTION: GP4 0x00541e4d
void __cdecl FUN_00541e4d(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    c.eax = 0xffffffffu;
    gp4::call_regs(0x0053e626, c);

    const uint8_t latch = GP4_GLOBAL(uint8_t, 0x007a9791);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(latch, 0xffu));
    if (latch == 0xffu) {
        if ((c.ecx & 0xffffu) != 0u) {
            c.eax = GP4_GLOBAL(uint32_t, 0x007ab178);
            gp4::call_regs(0x00541ed2, c);
        } else {
            c.eax &= 0xffffff00u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(0u));
            uint8_t* table = GP4_ARRAY(uint8_t, 0x007a9480);
            for (uint32_t i = 0; i < 0x300u; ++i) {
                table[i] = 0u;
            }
            c.edi = 0x007a9480u + 0x300u;
            c.ecx = 0u;
            gp4::call_regs(0x00541e39, c);
            GP4_GLOBAL(uint8_t, 0x007a9791) = 0u;
        }
    }
    *r = c;
}
GP4_IMPL(0x00541e4d, FUN_00541e4d, "regs(eax:u32, ecx:u32{=0,1,0x10000,0x1234}, ebx:u32, edx:u32, esi:ptr[0x304]:bytes) -> (eax, ebx, ecx, edx, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_00541f51+timer_00838c4c; gfields={0x007a9791:u8{0xff,0xff,0xff,0,1}, 0x007a9784:u32{=0,1,2,3}, 0x00b1c8c8:u32{=1,2}}")
