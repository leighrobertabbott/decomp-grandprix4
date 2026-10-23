#include <gp4/gp4.h>
#include <gp4/flags.h>

// Parser step: skips blanks (0x0052b302), one ':' or '=' separator (0x0052b310) and blanks again, stores
// the cursor at [0x0081d414] and reads a short name: an optional opening quote (' or ") becomes the
// delimiter (else a space). Up to four characters must differ from the delimiter, NUL and CR; the
// character after them must be the delimiter or a signed byte below ' ' (control or high). On success
// the four characters are widened to words at 0x007ab5c6, [0x00826e60] = 0xff, CF is cleared (the other
// flags are those of `inc esi`), eax is the last character, ebx the name start, ecx = 0, edi the end of
// the four words and esi is left one past the terminator. Otherwise the error text routine 0x0052b31c
// runs with the registers as they stood (eax = delimiter:char, ebx = name start, ecx = characters left,
// esi past the offending byte) and [0x0081d420] is set to 0xff. The `cmp ecx, 0 / jne` after the
// `loop` can never be taken (ecx is 0 there).
// FUNCTION: GP4 0x0052b40a
void __cdecl FUN_0052b40a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0052b302, c);
    gp4::call_regs(0x0052b310, c);
    gp4::call_regs(0x0052b302, c);

    const uint8_t* cursor = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(c.esi));
    GP4_GLOBAL(uint32_t, 0x0081d414) = c.esi;

    uint8_t al = static_cast<uint8_t>(c.eax);
    uint8_t ah = 0x20u;
    if (*cursor == 0x22u || *cursor == 0x27u) {
        al = *cursor;
        ++cursor;
        ah = al;
    }
    const uint8_t* name = cursor;

    uint32_t left = 4u;
    uint32_t flags = 0u;
    bool failed = false;
    for (;;) {
        al = *cursor;
        ++cursor;
        if (al == ah) {
            flags = gp4::flags::sub8(al, ah);
            failed = true;
            break;
        }
        if (al == 0u) {
            flags = gp4::flags::sub8(al, 0u);
            failed = true;
            break;
        }
        flags = gp4::flags::sub8(al, 0x0du);
        if (al == 0x0du) {
            failed = true;
            break;
        }
        --left;
        if (left == 0u) {
            break;
        }
    }

    if (!failed) {
        al = *cursor;
        ++cursor;
        flags = gp4::flags::sub8(al, ah);
        if (al != ah) {
            flags = gp4::flags::sub8(al, 0x20u);
            if (static_cast<int8_t>(al) >= 0x20) {
                failed = true;
            }
        }
    }

    if (failed) {
        c.eax = (c.eax & 0xffff0000u) | (static_cast<uint32_t>(ah) << 8) | al;
        c.ebx = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(name));
        c.ecx = left;
        c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(cursor));
        c.eflags = gp4::flags::merge(c.eflags, flags);
        gp4::call_regs(0x0052b31c, c);
        GP4_GLOBAL(uint8_t, 0x0081d420) = 0xffu;
        *r = c;
        return;
    }

    uint16_t* dst = reinterpret_cast<uint16_t*>(0x007ab5c6u);
    const uint8_t* src = name;
    uint32_t last = 0u;
    for (uint32_t i = 0u; i < 4u; ++i) {
        last = *src;
        ++src;
        *dst = static_cast<uint16_t>(last);
        ++dst;
    }
    GP4_GLOBAL(uint8_t, 0x00826e60) = 0xffu;

    const uint32_t nameAddr = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(name));
    c.eax = last;
    c.ebx = nameAddr;
    c.ecx = 0u;
    c.edi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(dst));
    c.esi = nameAddr + 5u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(nameAddr + 4u, 0u) & ~gp4::CF);
    *r = c;
}
GP4_IMPL(0x0052b40a, FUN_0052b40a, "regs(eax:u32, edx:u32, ebp:u32, esi:ptr[0x40]:u8{0x41,0x42,0x43,0x44,0x45,0x61,0x41,0x42,0x43,0x44,0x20,0x09,0x3a,0x3d,0x22,0x27,0,0x0d,0x80,0x7f}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=script_all_00835846; gfields={0x0081d410:ptr[0x40]:u8{=0x41,0x5a,0x61,0x30,0x39,0x20,0x3a,0x3d,0}, 0x0081d5fc*64/1:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}}")
