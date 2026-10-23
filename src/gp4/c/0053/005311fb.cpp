#include <gp4/gp4.h>
#include <gp4/flags.h>

static inline void storeByte(uint32_t address, uint32_t value) {
    *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(address)) = static_cast<uint8_t>(value);
}

// `mov byte [edi], value ; inc edi`.
static inline void putChar(gp4::Regs& c, uint32_t value) {
    storeByte(c.edi, value);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.edi, c.eflags));
    c.edi += 1u;
}

// `bh = 0 ; call 0x0054642c` on eax = value: the decimal formatter writes the number at edi and
// restores every register except edi; the flags are its.
static inline void putNumber(gp4::Regs& c, uint32_t value) {
    gp4::Regs n = c;
    n.eax = value;
    n.ebx &= 0xffff00ffu;
    gp4::call_regs(0x0054642c, n);
    c.edi = n.edi;
    c.eflags = n.eflags;
}

// Writes the section file text at 0x822300: the header comment (0x827343), then one line per section
// record (0x3c bytes from 0x827160, [0x7a97a4] + 1 of them):
//   "[<section name>] <type name> 128 <idx> <value> <idx> <value> ...\r\n"
// where the type name is entry [record + 5] of the string list at 0x827218 and a pair
// "<k> <dword at record + 0x28 + 4 * k>" follows for every bit k of the mask byte [record + 6].
// Registers and flags are what the callees leave.
// FUNCTION: GP4 0x005311fb
void __cdecl FUN_005311fb(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    c.edi = 0x00822300u;
    c.esi = 0x00827343u;
    gp4::call_regs(0x0054d7c0, c);

    c.ebx = 0x00827160u;
    c.ecx = 0u;
    for (;;) {
        const uint32_t index = c.ecx;
        putChar(c, 0x5bu);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ecx, 0x0bd0u));
        c.esi = c.ecx + 0x0bd0u;
        gp4::call_regs(0x0054d798, c);
        storeByte(c.edi, 0x5du);
        storeByte(c.edi + 1u, 0x20u);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.edi, 2u));
        c.edi += 2u;

        c.esi = 0x00827218u;
        c.ecx = GP4_FIELD(uint8_t, c.ebx, 5);
        gp4::call_regs(0x0054d0ac, c);
        gp4::call_regs(0x0054d7c0, c);
        putChar(c, 0x20u);

        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(0x80u));
        c.eax = 0x80u;
        putNumber(c, c.eax);
        putChar(c, 0x20u);

        c.edx = GP4_FIELD(uint8_t, c.ebx, 6);
        c.eax = 0u;
        for (;;) {
            const uint32_t bit = c.edx & 1u;
            c.edx >>= 1;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.edx) | (bit != 0u ? gp4::flags::CF : 0u));
            if (bit != 0u) {
                putNumber(c, c.eax);
                putChar(c, 0x20u);
                putNumber(c, GP4_FIELD(uint32_t, c.ebx, 0x28u + c.eax * 4u));
                putChar(c, 0x20u);
            }
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.eax, c.eflags));
            c.eax += 1u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 7u));
            if (c.eax == 7u) {
                break;
            }
        }

        storeByte(c.edi, 0x0du);
        storeByte(c.edi + 1u, 0x0au);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.edi, 2u));
        c.edi += 2u;

        c.ecx = index;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 0x3cu));
        c.ebx += 0x3cu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.ecx, c.eflags));
        c.ecx += 1u;
        const uint32_t count = GP4_GLOBAL(uint32_t, 0x007a97a4);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(count, c.eflags));
        c.eax = count + 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.ecx, c.eax));
        if (c.ecx == c.eax) {
            break;
        }
    }

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x005311fb, FUN_005311fb, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=items_0054d7c0; gfields={0x007a97a4:u32{=0,1,2,3}, 0x00838786*8/4:ptr[0x40]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}, 0x00827165*4/0x3c:u8{=0,1,2,3}, 0x00827166*4/0x3c:u8, 0x00827164*4/0x3c:u8, 0x00827167*4/0x3c:u8, 0x00827188*4/0x3c:u32, 0x0082718c*4/0x3c:u32, 0x00827190*4/0x3c:u32, 0x00827194*4/0x3c:u32, 0x00827198*4/0x3c:u32, 0x0082719c*4/0x3c:u32}")
