#include <gp4/gp4.h>
#include <gp4/flags.h>

namespace F = gp4::flags;

static inline void setFlags(gp4::Regs& c, uint32_t arith) {
    c.eflags = F::merge(c.eflags, arith);
}

// `inc r8`: the flags of add8(v, 1) with CF kept.
static inline uint32_t inc8Flags(uint32_t v, uint32_t inFlags) {
    return (F::add8(v, 1u) & ~1u) | (inFlags & 1u);
}

// `stosb` with the direction flag clear.
static inline void stosb(gp4::Regs& c, uint32_t value) {
    c.eax = (c.eax & 0xffffff00u) | value;
    GP4_FIELD(uint8_t, c.edi, 0) = static_cast<uint8_t>(value);
    c.edi += 1u;
}

// Builds the status caption of a menu item in the buffer 0x00823100 and draws it for the item record
// that was in esi (saved and restored around the build) with 0x0053bf57 (edx = the buffer).
//   [0x007ad898] == 5: script 0xb38, the decimal [0x0081d229], script 0xb39 (0xb3a when that value is
//     at most 1).
//   otherwise the 22 bytes at 0x007c2a48 are classified by their top two bits (0x80: dl counts them and
//     ah keeps the last such byte; 0x40/0xc0: dh counts them): script 0xe4 when no byte is 0x80,
//     script 0xb8f + (ah & 0x3f) for exactly one, else the decimal dl and script 0xe5; when
//     [0x007aafd3] == 0xff " (" + decimal dh + ")" follows.
// The text is NUL-terminated. pushal/popal restore every register; the flags are those 0x0053bf57 leaves.
// FUNCTION: GP4 0x0053c024
void __cdecl FUN_0053c024(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    const uint32_t item = r->esi;

    const uint32_t mode = GP4_GLOBAL(uint32_t, 0x007ad898);
    setFlags(c, F::sub32(mode, 5u));
    if (mode == 5u) {
        c.edi = 0x00823100u;
        c.esi = 0x0b38u;
        gp4::call_regs(0x0054d798, c);
        c.eax = GP4_GLOBAL(uint8_t, 0x0081d229);
        gp4::call_regs(0x0054dac1, c);
        const uint8_t count = GP4_GLOBAL(uint8_t, 0x0081d229);
        setFlags(c, F::sub8(count, 1u));
        c.esi = (count <= 1u) ? 0x0b3au : 0x0b39u;
        gp4::call_regs(0x0054d798, c);
    } else {
        const uint8_t* const bytes = GP4_ARRAY(const uint8_t, 0x007c2a48);
        const uint32_t first = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(bytes));
        c.eax = 0u;
        c.edx = 0u;
        for (uint32_t i = 0u; i < 0x16u; ++i) {
            const uint32_t b = bytes[i];
            const uint32_t top = b & 0xc0u;
            c.eax = (c.eax & 0xffffff00u) | top;
            setFlags(c, F::logic8(top));
            if (top != 0u) {
                setFlags(c, F::sub8(top, 0x80u));
                if (top == 0x80u) {
                    c.eax = (c.eax & 0xffff00ffu) | (b << 8);
                    setFlags(c, inc8Flags(c.edx & 0xffu, c.eflags));
                    c.edx = (c.edx & 0xffffff00u) | ((c.edx + 1u) & 0xffu);
                } else {
                    const uint32_t high = (c.edx >> 8) & 0xffu;
                    setFlags(c, inc8Flags(high, c.eflags));
                    c.edx = (c.edx & 0xffff00ffu) | (((high + 1u) & 0xffu) << 8);
                }
            }
            setFlags(c, F::inc32(first + i, c.eflags));
        }
        c.ebx = first + 0x16u;
        c.ecx = 0u;
        c.edi = 0x00823100u;

        const uint32_t dl = c.edx & 0xffu;
        setFlags(c, F::sub8(dl, 1u));
        if (dl == 1u) {
            c.esi = (c.eax >> 8) & 0xffu;
            c.esi &= 0x3fu;
            setFlags(c, F::logic32(c.esi));
            setFlags(c, F::add32(c.esi, 0x0b8fu));
            c.esi += 0x0b8fu;
            gp4::call_regs(0x0054d798, c);
        } else if (dl > 1u) {
            c.eax = dl;
            gp4::call_regs(0x0054dac1, c);
            c.esi = 0x00e5u;
            gp4::call_regs(0x0054d798, c);
        } else {
            c.esi = 0x00e4u;
            gp4::call_regs(0x0054d798, c);
        }

        setFlags(c, F::sub8(GP4_GLOBAL(uint8_t, 0x007aafd3), 0xffu));
        if (GP4_GLOBAL(uint8_t, 0x007aafd3) == 0xffu) {
            stosb(c, 0x20u);
            stosb(c, 0x28u);
            c.eax = (c.edx >> 8) & 0xffu;
            gp4::call_regs(0x0054dac1, c);
            stosb(c, 0x29u);
        }
    }
    stosb(c, 0u);

    c.esi = item;
    c.edx = 0x00823100u;
    gp4::call_regs(0x0053bf57, c);
    r->eflags = F::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053c024, FUN_0053c024, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16,0xc:u8{=0,1,2},0x1f:u8{=0,0x10,0x20,0x30,0x80,0x90,0xa0,0xb0}}, ebp:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=items_0054d7c0+list_00549db9+pool_00549db9+textout_0054d211; gfields={0x007ad898:i32{=5,0,1,3}, 0x0081d229:u8{=0,1,2,3,99}, 0x007aafd3:u8{=0xff,0,0xff}, 0x007c2a48*22/1:u8{=0,0,0,0,0,0,0,0,0,0,0x40,0x80,0xc0,0x95}, 0x00838526*3/4:ptr[0x40]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}, 0x00835bd6*2/4:ptr[0x40]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}, 0x00838682*64/4:ptr[0x40]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}, 0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
