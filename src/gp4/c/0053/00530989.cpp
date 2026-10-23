#include <gp4/gp4.h>
#include <gp4/flags.h>

// Copies the section name of a "[name]" line from esi into the buffer 0x823300 (at most 0x27 bytes,
// stopping before the ']'), terminates it and skips one character. Then the name is looked up among
// the [0x7a97a4] + 1 section names (string ids 0xbd0 and up, each resolved with 0x0054d1ad and
// compared with the copy by 0x0054e581). When one matches, ebx = its record (0x827160 + 0x3c * index)
// and the rest of the line is handed to 0x005309eb; otherwise nothing more happens. Registers and
// flags are what the loop and the callees leave.
// FUNCTION: GP4 0x00530989
void __cdecl FUN_00530989(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    c.edi = 0x00823300u;
    c.ecx = 0x27u;
    for (;;) {
        const uint32_t ch = *reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(c.esi));
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(ch, 0x5du));
        if (ch == 0x5du) {
            break;
        }
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.ecx));
        if (c.ecx == 0u) {
            break;
        }
        *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi)) = static_cast<uint8_t>(ch);
        c.edi += 1u;
        c.esi += 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.ecx, c.eflags));
        c.ecx -= 1u;
    }
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.esi, c.eflags));
    c.esi += 1u;
    c.eax &= 0xffffff00u;
    *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi)) = 0;
    c.edi += 1u;

    const uint32_t last = GP4_GLOBAL(uint32_t, 0x007a97a4);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(last, c.eflags));
    c.ecx = last + 1u;
    c.ebx = 0x0bd0u;
    for (;;) {
        c.edi = 0x00823300u;
        const uint32_t text = c.esi;
        c.esi = c.ebx;
        gp4::call_regs(0x0054d1ad, c);
        gp4::call_regs(0x0054e581, c);
        c.esi = text;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        if (c.eax != 0u) {
            break;
        }
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.ebx, c.eflags));
        c.ebx += 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.ecx, c.eflags));
        c.ecx -= 1u;
        if (c.ecx == 0u) {
            break;
        }
    }

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
    if (c.eax != 0u) {
        const uint32_t count = GP4_GLOBAL(uint32_t, 0x007a97a4);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(count, c.eflags));
        c.eax = count + 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, c.ecx));
        c.eax -= c.ecx;
        c.eax *= 0x3cu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, 0x00827160u));
        c.eax += 0x00827160u;
        c.ebx = c.eax;
        gp4::call_regs(0x005309eb, c);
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
GP4_IMPL(0x00530989, FUN_00530989, "regs(edx:u32, esi:ptr[0x40]:{0:u8{=0x5d,0x5d,0x41,0x42,0x61}, 1*15/1:u8{=0x20,0x61,0x62,0x0d,0x00,0x41,0x41,0x42,0x42,0x61,0x62,0x20,0x5d}}) -> (eax, ebx, ecx, edx, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007a97a4:u32{=0,1,2,3,5}, 0x00838786*8/4:ptr[0x40]:u8{=0,0x41,0x42}, 0x0082724b*2/8:ptr[2]:u8{=0x61,0x62}, 0x0082724f*2/8:u32{=1,2,3,4,4,0x100}}")
