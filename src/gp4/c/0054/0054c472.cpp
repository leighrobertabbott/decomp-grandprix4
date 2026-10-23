#include <gp4/gp4.h>
#include <gp4/flags.h>

// system.txt line loop: while the byte at esi is not NUL, looks the key at esi up in the key table at
// 0x008339ec with the matcher 0x0054c4d3 (entries {name, handler}); on a match skips the blanks, '=' and
// the blanks after it (0x0054c54d) and, when the '=' was there, calls the entry's handler (dword +4) with
// esi on the value. Every line, matched or not, ends by skipping to the next line (0x0054c562). The
// registers and flags thread through the calls; the loop leaves the flags of `cmp byte [esi], 0`.
// FUNCTION: GP4 0x0054c472
void __cdecl FUN_0054c472(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    for (;;) {
        const uint32_t ch = GP4_FIELD(uint8_t, c.esi, 0);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(ch, 0u));
        if (ch == 0u) {
            break;
        }
        c.eax = 0x008339ecu;
        gp4::call_regs(0x0054c4d3, c);
        if ((c.eflags & gp4::flags::CF) == 0u) {
            gp4::call_regs(0x0054c54d, c);
            if ((c.eflags & gp4::flags::CF) == 0u) {
                gp4::call_regs(GP4_FIELD(uint32_t, c.eax, 4), c);
            }
        }
        gp4::call_regs(0x0054c562, c);
    }
    *r = c;
}
GP4_IMPL(0x0054c472, FUN_0054c472, "regs(esi:ptr[0x60]:{0*4/9:u8{=0x61,0x62}, 1*4/9:u8{=0x61,0x62}, 2*4/9:u8{=0x20}, 3*4/9:u8{=0x3d,0x3d,0x41}, 4*4/9:u8{=0x20}, 5*4/9:u8{=0x31,0x61,0x62}, 6*4/9:u8{=0x30,0x20}, 7*4/9:u8{=0x0d}, 8*4/9:u8{=0x0a}}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); gfields={0x008339ec*6/8:ptr[2]:u8{=0x61,0x62}}")
