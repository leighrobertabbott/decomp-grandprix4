#include <gp4/gp4.h>
#include <gp4/flags.h>

// Compress-and-verify wrapper for the save-file packer. 0x00536b33 compresses the ecx bytes at esi into the
// buffer at edi (CF set when the output would not fit). When it succeeds, 0x0053707b expands the stream again
// (esi = [0x829718], the compressed data, edi = [0x829710], the original) and CF flags a mismatch. On
// success ecx = compressed length ([0x82971c] - [0x829718]) and CF is cleared; on either failure the
// registers and flags are whatever the failing callee left.
// FUNCTION: GP4 0x00536b0b
void __cdecl FUN_00536b0b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x00536b33, c);
    if ((c.eflags & gp4::CF) == 0u) {
        c.esi = GP4_GLOBAL(uint32_t, 0x00829718);
        c.edi = GP4_GLOBAL(uint32_t, 0x00829710);
        gp4::call_regs(0x0053707b, c);
        if ((c.eflags & gp4::CF) == 0u) {
            const uint32_t end = GP4_GLOBAL(uint32_t, 0x0082971c);
            const uint32_t start = GP4_GLOBAL(uint32_t, 0x00829718);
            c.ecx = end - start;
            const uint32_t arith = gp4::flags::sub32(end, start) & ~gp4::flags::CF;   // sub ecx, [..]; clc
            c.eflags = gp4::flags::merge(c.eflags, arith);
        }
    }
    *r = c;
}
GP4_IMPL(0x00536b0b, FUN_00536b0b, "regs(ecx:u32[0..0x40], esi:ptr[0x48]:u8{=0,0,0,1,2}, edi:ptr[0x100]:bytes) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00829278:ptr[0x20000]:bytes, 0x00829704:u32{=0xfffffffe}}")
