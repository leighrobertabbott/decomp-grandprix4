#include <gp4/gp4.h>
#include <gp4/flags.h>

// Writes the "too slow" notice text for a time value (eax; also kept in ebx), the variant of 0x00547166 that
// reads [0x00831a55] / [0x00831a45] and leaves at once when eax is zero. The value is scaled by
// [0x00831a55] * 360000000 / eax when the high dword of the 64-bit product is below eax (otherwise it is used as it
// is), then divided by [0x00831a5d] (zero gives zero). When the byte [0x008222ec] is 0xff and the dword
// [0x00822280] is set, [0x00831a45] is subtracted and the routine ends at once if the result is positive
// (signed). Otherwise the fixed-point number writer 0x0054db64 formats the value (bh = 0x80: signed, edx = 3
// decimal places) at edi and the script text 0x374 (0x375 when the word [0x007ad8ac] is set) is expanded after it
// by 0x0054d798. Every register comes back as the last callee leaves it.
// FUNCTION: GP4 0x00546e2b
void __cdecl FUN_00546e2b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
    if (c.eax == 0u) {
        r->eflags = c.eflags;
        return;
    }

    c.ebx = c.eax;
    const uint64_t product = static_cast<uint64_t>(GP4_GLOBAL(uint32_t, 0x00831a55)) * 0x15752a00u;
    const uint32_t high = static_cast<uint32_t>(product >> 32);
    c.edx = high;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.ebx, high));
    if (c.ebx > high) {
        uint32_t remainder;
        c.eax = gp4::div64(product, c.ebx, &remainder);
        c.edx = remainder;
    } else {
        c.eax = c.ebx;
        c.edx = 0u;
    }

    const uint32_t divisor = GP4_GLOBAL(uint32_t, 0x00831a5d);
    c.edx = 0u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(divisor, 0u));
    if (divisor != 0u) {
        uint32_t remainder;
        c.eax = gp4::div64(static_cast<uint64_t>(c.eax), divisor, &remainder);
        c.edx = remainder;
    } else {
        c.eax = divisor;
        c.edx = 0u;
    }

    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x008222ec);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        const uint32_t armed = GP4_GLOBAL(uint32_t, 0x00822280);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(armed, 0u));
        if (armed != 0u) {
            const uint32_t limit = GP4_GLOBAL(uint32_t, 0x00831a45);
            const uint32_t flags = gp4::flags::sub32(c.eax, limit);
            const bool greater = static_cast<int32_t>(c.eax) > static_cast<int32_t>(limit);
            c.eax -= limit;
            c.eflags = gp4::flags::merge(c.eflags, flags);
            if (greater) {
                r->eax = c.eax;
                r->ebx = c.ebx;
                r->edx = c.edx;
                r->eflags = gp4::flags::merge(r->eflags, c.eflags);
                return;
            }
        }
    }

    c.ebx = (c.ebx & 0xffff00ffu) | 0x8000u;
    c.edx = 3u;
    gp4::call_regs(0x0054db64, c);
    const uint32_t word = GP4_GLOBAL(uint16_t, 0x007ad8ac);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(word, 0u));
    c.esi = word != 0u ? 0x375u : 0x374u;
    gp4::call_regs(0x0054d798, c);
    *r = c;
}
GP4_IMPL(0x00546e2b, FUN_00546e2b, "regs(eax:u32{0,0,1,1000,5000,360000000,0x15752a00,0x7fffffff,0xffffffff}, ecx:u32, edx:u32, esi:u32, edi:ptr[0x100]:bytes, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846; gfields={0x00831a55:u32{=0,1,100,0x10000000,0xffffffff}, 0x00831a5d:u32{=0,1,3,100,1000}, 0x008222ec:u8{=0xff,0xff,0}, 0x00822280:u32{=0,1}, 0x00831a45:u32{=0,100,5000,0x7fffffff,0x80000000}, 0x007ad8ac:u16{=0,1}}")
