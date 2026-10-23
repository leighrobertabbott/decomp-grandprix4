#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal wrapper: walks the three 0x3c-byte device records at 0x00827160 (ebx = record, ecx = 3..1) and runs
// the rate-table builder 0x00530e10 on every record whose type byte +5 is 4. The builder and popal restore
// every register, so only the flags remain: those of the final `dec ecx` (CF kept from the `add ebx, 0x3c`).
// FUNCTION: GP4 0x00530df2
void __cdecl FUN_00530df2(gp4::Regs* r) {
    const uint8_t* record = GP4_ARRAY(const uint8_t, 0x00827160);
    uint32_t ebx = 0x00827160u;
    uint32_t count = 3u;
    uint32_t arith = 0u;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    do {
        const uint32_t type = record[5];
        arith = gp4::flags::sub8(type, 4u);
        if (type == 4u) {
            c.ebx = ebx;
            c.ecx = count;
            gp4::call_regs(0x00530e10, c);
        }
        const uint32_t carry = gp4::flags::add32(ebx, 0x3cu);
        ebx += 0x3cu;
        record += 0x3c;
        arith = gp4::flags::dec32(count, carry);
        --count;
    } while (count != 0u);
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x00530df2, FUN_00530df2, "regs() -> (cf, pf, af, zf, sf, of); globals=layout=rate_00530e10; gfields={0x00827160*3/0x3c:u32{=0,0,1,2}, 0x00827164*3/0x3c:u8, 0x00827165*3/0x3c:u8{=4,4,0,1}, 0x0082716c*3/0x3c:u32{=0,1}, 0x00827170*3/0x3c:u32{=0,1,2,3,4}, 0x00827188*2/4:u32{=0,0,1,0x10000,0x100000,0x1fffff,0xfff00000,0xffe00000,0xffffffff}, 0x00827190*3/4:u32{=0,0,0,1,0x10000,0x400000,0x1000000,0x7fff0000,0x80000000,0xffff0000,0xff000000,0x12345678,0xedcba988}}")
