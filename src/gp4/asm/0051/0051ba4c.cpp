#include <gp4/gp4.h>
#include <gp4/flags.h>

// Fills four consecutive rows (256 bytes apart) of a palette-like byte table. For each of the four
// steps k = 1..4 of the counter word [0x00933a0c] it runs the colour pipeline: 0x0051baa8 blends the
// hue/saturation/value record [0x00933a62] of the table at 0x007c535c by k, 0x0051b2ea turns it into an
// RGB word triple and 0x0051b645 finds the nearest entry of the table at 0x007c4d5c (index in al); that
// byte is stored at [edi + ((k - 1) << 8)] with edi = eax + [0x00933a62]. The three callees keep every
// register (eax = the nearest index, the upper bits as left by 0x0051b645), so the registers flow from one
// call to the next as in the original. The flags are those of the last iteration: CF of
// `sub bh, 1`, the others of `inc word [0x00933a0c]`.
// FUNCTION: GP4 0x0051ba4c
void __cdecl FUN_0051ba4c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.edi = static_cast<uint32_t>(GP4_GLOBAL(uint16_t, 0x00933a62)) + r->eax;
    GP4_GLOBAL(uint16_t, 0x00933a0c) = 1u;
    GP4_GLOBAL(uint32_t, 0x0096a3d0) = 0x007c535cu;
    c.ecx = 4u;

    uint32_t arith = 0u;
    do {
        gp4::call_regs(0x0051baa8u, c);
        GP4_GLOBAL(uint32_t, 0x0096a3d4) = 0x007c4d5cu;
        gp4::call_regs(0x0051b2eau, c);
        gp4::call_regs(0x0051b645u, c);

        const uint16_t step = GP4_GLOBAL(uint16_t, 0x00933a0c);
        const uint16_t shifted = static_cast<uint16_t>(step << 8);      // shl bx, 8
        const uint32_t high = shifted >> 8;
        arith = gp4::flags::sub8(high, 1u);                              // sub bh, 1
        const uint16_t bx = static_cast<uint16_t>(static_cast<uint16_t>(((high - 1u) & 0xffu) << 8) | (shifted & 0xffu));
        c.ebx = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(bx)));   // movsx ebx, bx
        *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi + c.ebx)) = static_cast<uint8_t>(c.eax);
        GP4_GLOBAL(uint16_t, 0x00933a0c) = static_cast<uint16_t>(step + 1u);
        arith = gp4::flags::inc16(step, arith);                          // inc word [0x00933a0c]
        c.ecx -= 1u;                                                     // loop
    } while (c.ecx != 0u);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edi = c.edi;
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x0051ba4c, FUN_0051ba4c, "regs(eax:ptr[0x800]:bytes) -> (eax, ebx, ecx, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=pts_0051b645; gfields={0x00933a62:u16[0..255], 0x00933a0a:u16, 0x00933a70:i32{=0x100,0x200,0x1000,0x4000,0x10000,-0x100,-0x4000}}")
