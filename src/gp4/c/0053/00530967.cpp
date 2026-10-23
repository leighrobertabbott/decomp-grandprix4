#include <gp4/gp4.h>
#include <gp4/flags.h>

static inline uint8_t byteAt(uint32_t address) {
    return *reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(address));
}

// Config-text line loop over the buffer at 0x00822300: for every line it skips blanks (0x0054c53f), when the
// line starts with '[' steps over it and parses the section (0x00530989), then skips to the next line
// (0x0054c562); it stops at the terminating NUL. Registers and flags flow from one callee to the next, so
// everything the last callee (or the closing `cmp byte [esi], 0`) leaves is the result.
// FUNCTION: GP4 0x00530967
void __cdecl FUN_00530967(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.esi = 0x00822300u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(byteAt(c.esi), 0u));
    while (byteAt(c.esi) != 0u) {
        gp4::call_regs(0x0054c53f, c);
        const uint8_t ch = byteAt(c.esi);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(ch, 0x5bu));
        if (ch == 0x5bu) {
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.esi, c.eflags));
            c.esi += 1u;
            gp4::call_regs(0x00530989, c);
        }
        gp4::call_regs(0x0054c562, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(byteAt(c.esi), 0u));
    }
    *r = c;
}
GP4_IMPL(0x00530967, FUN_00530967, "regs(edx:u32) -> (eax, ebx, ecx, edx, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00822300*64/1:u8{=0x5b,0x5b,0x41,0x42,0x61,0x5d,0x20,0x09,0x0d,0x0a,0x0d,0x0a,0x00}, 0x00822340*8/1:u8{=0}, 0x007a97a4:u32{=0,1,2,3,5}, 0x00838786*8/4:ptr[0x40]:u8{=0,0x41,0x42}, 0x0082724b*2/8:ptr[2]:u8{=0x61,0x62}, 0x0082724f*2/8:u32{=1,2,3,4,4,0x100}}")
