#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the "too slow" notice for a time value (eax; also kept in ebx). The value is scaled by
// [0x00831a59] * 360000000 / eax when the 64-bit product's high dword is below eax (otherwise the value is
// used as it is), then divided by [0x00831a5d] (zero gives zero). When the byte [0x008222ec] is 0xff and the
// dword [0x00822280] is set, [0x00831a49] is subtracted and the routine ends at once if the result is
// positive (signed). Otherwise the decimal places count [0x0083155c] becomes 3, the fixed-point formatter
// 0x005464aa writes the number at the buffer 0x00823100 (bh = 0x80: signed) followed by the space pair of
// 0x0054da9d, the script text 0x374 (0x375 when the word [0x007ad8ac] is set) is expanded after it with
// 0x0054d798 and the buffer is drawn with 0x005461e9 between two GDI object selects (0x00546636 with
// [0x00b1bf20] and [0x00b1bf24]). Every register comes back as the last callee leaves it.
// FUNCTION: GP4 0x00545147
void __cdecl FUN_00545147(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.ebx = c.eax;
    const uint64_t product = static_cast<uint64_t>(GP4_GLOBAL(uint32_t, 0x00831a59)) * 0x15752a00u;
    const uint32_t high = static_cast<uint32_t>(product >> 32);
    c.edx = high;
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
    if (divisor != 0u) {
        uint32_t remainder;
        c.eax = gp4::div64(static_cast<uint64_t>(c.eax), divisor, &remainder);
        c.edx = remainder;
    } else {
        c.eax = divisor;
        c.edx = 0u;
    }

    c.edi = 0x00823100u;
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x008222ec);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        const uint32_t armed = GP4_GLOBAL(uint32_t, 0x00822280);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(armed, 0u));
        if (armed != 0u) {
            const uint32_t limit = GP4_GLOBAL(uint32_t, 0x00831a49);
            const uint32_t flags = gp4::flags::sub32(c.eax, limit);
            const bool greater = static_cast<int32_t>(c.eax) > static_cast<int32_t>(limit);
            c.eax -= limit;
            c.eflags = gp4::flags::merge(c.eflags, flags);
            if (greater) {
                r->eax = c.eax;
                r->ebx = c.ebx;
                r->edx = c.edx;
                r->edi = c.edi;
                r->eflags = gp4::flags::merge(r->eflags, c.eflags);
                return;
            }
        }
    }

    GP4_GLOBAL(uint32_t, 0x0083155c) = 3;
    c.ebx = (c.ebx & 0xffff00ffu) | 0x8000u;
    gp4::call_regs(0x005464aa, c);
    gp4::call_regs(0x0054da9d, c);
    const uint32_t word = GP4_GLOBAL(uint16_t, 0x007ad8ac);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(word, 0u));
    c.esi = word != 0u ? 0x375u : 0x374u;
    gp4::call_regs(0x0054d798, c);
    const uint32_t select1[1] = {GP4_GLOBAL(uint32_t, 0x00b1bf20)};
    gp4::call_regs_stdcall(0x00546636, c, select1);
    c.esi = 0x00823100u;
    gp4::call_regs(0x005461e9, c);
    const uint32_t select2[1] = {GP4_GLOBAL(uint32_t, 0x00b1bf24)};
    gp4::call_regs_stdcall(0x00546636, c, select2);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00545147, FUN_00545147, "regs(eax:u32{0,0,1,1000,5000,360000000,0x15752a00,0x7fffffff,0xffffffff}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846+cursor_00545f09+surf_0054654a; gfields={0x00831a59:u32{=0,1,100,0x10000000,0xffffffff}, 0x00831a5d:u32{=0,1,3,100,1000}, 0x008222ec:u8{=0xff,0xff,0}, 0x00822280:u32{=0,1}, 0x00831a49:u32{=0,100,5000,0x7fffffff,0x80000000}, 0x007ad8ac:u16{=0,1}}")
