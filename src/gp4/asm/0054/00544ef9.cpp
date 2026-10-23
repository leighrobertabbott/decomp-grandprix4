#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws a rate/time figure at the text cursor. The input eax is a divisor: ([0x00831a55] * 360000000) / eax
// (a 64-bit product; when eax is not above its high half the quotient step is skipped and eax stays as it is),
// then divided by [0x00831a5d] (zero gives 0). When the byte [0x008222ec] is 0xff and the dword [0x00822280]
// is nonzero, [0x00831a45] is subtracted and a positive (signed) result ends the routine without drawing.
// Otherwise the decimal places [0x0083155c] are set to 3, the value is formatted as a signed number at the
// buffer 0x00823100 (0x005464aa, bh = 0x80), a space is appended (0x0054da9d), the text script 0x374 (0x375
// when the word [0x007ad8ac] is nonzero) is expanded after it (0x0054d798), the font object [0x00b1bf20] is
// selected (0x00546636), the buffer is drawn (0x005461e9) and the object [0x00b1bf24] is selected again.
// Every register is whatever the last callee leaves; the flags are those of the last call or compare.
// FUNCTION: GP4 0x00544ef9
void __cdecl FUN_00544ef9(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t divisor = r->eax;
    c.ebx = divisor;

    const uint64_t scaled = static_cast<uint64_t>(GP4_GLOBAL(uint32_t, 0x00831a55)) * 0x15752a00u;
    const uint32_t high = static_cast<uint32_t>(scaled >> 32);
    uint32_t quotient;
    uint32_t remainder = 0u;
    uint32_t f = gp4::flags::sub32(divisor, high);
    if (divisor > high) {
        quotient = gp4::div64(scaled, divisor, &remainder);
    } else {
        quotient = divisor;
    }

    const uint32_t count = GP4_GLOBAL(uint32_t, 0x00831a5d);
    f = gp4::flags::sub32(count, 0u);
    if (count != 0u) {
        quotient = gp4::div64(static_cast<uint64_t>(quotient), count, &remainder);
    } else {
        quotient = count;
        remainder = 0u;
    }

    uint32_t value = quotient;
    bool draw = true;
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x008222ec);
    f = gp4::flags::sub8(mode, 0xffu);
    if (mode == 0xffu) {
        const uint32_t selected = GP4_GLOBAL(uint32_t, 0x00822280);
        f = gp4::flags::sub32(selected, 0u);
        if (selected != 0u) {
            const uint32_t limit = GP4_GLOBAL(uint32_t, 0x00831a45);
            f = gp4::flags::sub32(value, limit);
            draw = static_cast<int32_t>(value) <= static_cast<int32_t>(limit);
            value = value - limit;
        }
    }

    c.eax = value;
    c.edx = remainder;
    c.edi = 0x00823100u;
    c.eflags = gp4::flags::merge(c.eflags, f);

    if (draw) {
        GP4_GLOBAL(uint32_t, 0x0083155c) = 3u;
        c.ebx = (c.ebx & 0xffff00ffu) | 0x8000u;
        gp4::call_regs(0x005464aa, c);
        gp4::call_regs(0x0054da9d, c);

        const uint32_t language = GP4_GLOBAL(uint16_t, 0x007ad8ac);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(language, 0u));
        c.esi = (language == 0u) ? 0x374u : 0x375u;
        gp4::call_regs(0x0054d798, c);

        const uint32_t firstObject[1] = {GP4_GLOBAL(uint32_t, 0x00b1bf20)};
        gp4::call_regs_stdcall(0x00546636, c, firstObject);
        c.esi = 0x00823100u;
        gp4::call_regs(0x005461e9, c);
        const uint32_t secondObject[1] = {GP4_GLOBAL(uint32_t, 0x00b1bf24)};
        gp4::call_regs_stdcall(0x00546636, c, secondObject);
    }

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00544ef9, FUN_00544ef9, "regs(eax:u32, ecx:u32, esi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=cursor_00545f09+surf_0054654a+script_all_00835846; gfields={0x00831560:u32[0x80..0x100], 0x00831a55:u32{=0,1,12,13,100,0x10000,0x7fffffff,0xffffffff}, 0x00831a5d:u32{=0,1,2,3,100,0xffff,0xffffffff}, 0x008222ec:u8{=0xff,0xff,0,1}, 0x00822280:u32{=0,1,2}, 0x007ad8ac:u16{=0,1,0x100}}")
