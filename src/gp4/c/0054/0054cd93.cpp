#include <gp4/gp4.h>
#include <gp4/flags.h>

// Builds the string-pointer table at 0x0083585a after the language file (pointer at 0x00838bcc:
// a dword string count, expected 0xb90, then the byte-code strings) has been read. A wrong count
// calls the (empty) error hook 0x0054e232 with esi = 0x0054cdb1. Then, in order: one entry per
// file string (0xb8b, each skipped by 0x0054d0b9), 0x16 driver names (0x007c2b3c, stride 0x18),
// 2 x 0xb team names (0x007c2d4c / 0x007c2ddb, stride 0xd), 8 entries 0x007ab5b4+0x21 (stride 0x34),
// min(count, 4) strings from 0x00829162 (count 0x0082915a) padded to 4 with the empty string
// 0x00835807, min(count, 8) strings from 0x00831584 (count 0x0083157c) padded to 8, the 3D
// device names at 0x0066bac0 (stride 0x200, up to 3, copied to 0x0083892e and cut to 0x27 chars
// with "..."; their number goes to 0x007a97a4) padded to 2, 0x3c empty entries, 0x00823100..
// 0x00823400, and 0x22 more empty entries. pushal/popal: registers are preserved; the flags are
// those of the final `dec ecx` (CF of the `add edi, 4` before it).
static __declspec(noinline) uint32_t OffsetOf(const void* base, uint32_t offset) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(base)) + offset;
}

// FUNCTION: GP4 0x0054cd93
void __cdecl FUN_0054cd93(gp4::Regs* r) {
    const uint32_t empty = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x00835807)));
    gp4::Regs c = *r;

    const uint32_t* text = GP4_GLOBAL(const uint32_t*, 0x00838bcc);
    const uint32_t count = text[0];
    c.eax = count;
    c.ecx = 0xb8bu;
    c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(text + 1));
    if (count != 0xb90u) {
        gp4::Regs e = c;
        e.esi = 0x0054cdb1u;
        gp4::call_regs(0x0054e232, e);
    }

    uint32_t* out = GP4_ARRAY(uint32_t, 0x0083585a);
    for (uint32_t n = 0xb8bu; n != 0u; --n) {
        *out++ = c.esi;
        gp4::call_regs(0x0054d0b9, c);
    }

    for (uint32_t i = 0; i < 0x16u; ++i) {
        *out++ = OffsetOf(GP4_ARRAY(const char, 0x007c2b3c), i * 0x18u);
    }
    for (uint32_t i = 0; i < 0xbu; ++i) {
        *out++ = OffsetOf(GP4_ARRAY(const char, 0x007c2d4c), i * 0xdu);
    }
    for (uint32_t i = 0; i < 0xbu; ++i) {
        *out++ = OffsetOf(GP4_ARRAY(const char, 0x007c2ddb), i * 0xdu);
    }
    for (uint32_t i = 0; i < 8u; ++i) {
        *out++ = OffsetOf(GP4_ARRAY(const char, 0x007ab5b4), 0x21u + i * 0x34u);
    }

    uint32_t n = GP4_GLOBAL(uint32_t, 0x0082915a);
    if (n > 4u) n = 4u;
    c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x00829162)));
    for (; n != 0u; --n) {
        *out++ = c.esi;
        gp4::call_regs(0x0054d0b9, c);
    }
    for (uint32_t pad = 4u - GP4_GLOBAL(uint32_t, 0x0082915a); pad != 0u; --pad) {
        *out++ = empty;
    }

    n = GP4_GLOBAL(uint32_t, 0x0083157c);
    if (n > 8u) n = 8u;
    if (n != 0u) {
        c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x00831584)));
        for (; n != 0u; --n) {
            *out++ = c.esi;
            gp4::call_regs(0x0054d0b9, c);
        }
    }
    for (uint32_t pad = 8u - GP4_GLOBAL(uint32_t, 0x0083157c); pad != 0u; --pad) {
        *out++ = empty;
    }

    const char* name = GP4_ARRAY(const char, 0x0066bac0);
    char* dst = GP4_ARRAY(char, 0x0083892e);
    uint32_t devices = 0;
    while (*name != 0 && devices < 3u) {
        *out++ = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(dst));
        ++devices;
        const char* s = name;
        uint32_t room = 0x27u;
        while (*s != 0 && room != 0u) {
            *dst++ = *s++;
            --room;
        }
        if (room == 0u) {
            dst[-1] = '.';
            dst[-2] = '.';
            dst[-3] = '.';
        }
        *dst++ = 0;
        name += 0x200;
    }
    GP4_GLOBAL(uint32_t, 0x007a97a4) = devices;
    for (uint32_t pad = 2u - GP4_GLOBAL(uint32_t, 0x007a97a4); pad != 0u; --pad) {
        *out++ = empty;
    }

    for (uint32_t i = 0; i < 0x1au + 0x22u; ++i) {
        *out++ = empty;
    }
    out[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x00823100)));
    out[1] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x00823200)));
    out[2] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x00823300)));
    out[3] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x00823400)));
    out += 4;
    for (uint32_t i = 0; i < 0x17u + 0xbu; ++i) {
        *out++ = empty;
    }
    const uint32_t lastEntry = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(out - 1));
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::dec32(1u, gp4::flags::add32(lastEntry, 4u)));
}
GP4_IMPL(0x0054cd93, FUN_0054cd93, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x00838bcc:ptr[0x4000]:{0:u32{=0xb90,0xb90,0xb90,0x10,0xb91}, 4*0xfff/4:u32{=0,0,0x41004100,0x00410041,0x20ff0041,0x41414100,0x00ff0000}}, 0x0082915a:u32{=0,1,2,3,4}, 0x00829162*0x80/1:u8{=0,0,0x41,0x20}, 0x0083157c:u32{=0,1,2,3,4,5,6,7,8}, 0x00831584*0x100/1:u8{=0,0,0x41,0x20}, 0x0066bac0*0x30/1:u8[0..39], 0x0066bac0:u8{=0,0x53,0x53}, 0x0066bcc0*0x30/1:u8[0..39], 0x0066bcc0:u8{=0,0x41,0x42}, 0x0066bec0:u8{=0}}")
