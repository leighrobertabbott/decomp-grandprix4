#include <gp4/gp4.h>
#include <gp4/flags.h>

// Formats a clock time into the text buffer at edi. eax packs the time (top byte hour, then minutes, seconds, hundredths) and is stored in the dword [0x0081d38c]; the hour byte
// [0x0081d38f] is written through the number writer 0x0054dad5 (bh = 0, bl = 0x16 = '0'; the width in cl is the
// caller's), then the separator byte [0x0082974c], the minutes byte [0x0081d38e] and the separator [0x0082974d]
// (both numbers zero-padded to two digits: bh = 0x40, bl = 0x16, cl = 2) and the seconds byte [0x0081d38d]. With the
// 12-hour flag byte [0x00829752] clear the hour is reduced by 12 once it passes noon and the script text id in esi
// becomes 0x43 (before noon) or 0x44 (noon and after); with the flag set esi is 0 (no suffix). The script text in esi is
// then expanded after the seconds by 0x0054d798 and the buffer is closed with a NUL byte. Registers and flags are what the
// text interpreter leaves (the writer keeps all but edi, which moves past the digits).
// FUNCTION: GP4 0x0052b0ea
void __cdecl FUN_0052b0ea(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint32_t, 0x0081d38c) = c.eax;
    uint32_t hour = GP4_GLOBAL(uint8_t, 0x0081d38f);

    const uint8_t twelveHour = GP4_GLOBAL(uint8_t, 0x00829752);
    uint32_t arith = gp4::flags::sub8(twelveHour, 0u);
    if (twelveHour != 0u) {
        c.esi = 0u;
    } else {
        c.esi = 0x43u;
        arith = gp4::flags::sub32(hour, 0xcu);
        if (hour >= 0xcu) {
            c.esi = 0x44u;
            if (hour != 0xcu) {
                hour -= 0xcu;
            }
        }
    }
    c.eflags = gp4::flags::merge(c.eflags, arith);

    c.eax = hour;
    c.ebx = (c.ebx & 0xffff0000u) | 0x0016u;
    gp4::call_regs(0x0054dad5, c);

    uint8_t* out = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi));
    const uint8_t sep1 = GP4_GLOBAL(uint8_t, 0x0082974c);
    *out = sep1;
    c.edi += 1u;
    c.eax = (c.eax & 0xffffff00u) | sep1;

    c.eax = GP4_GLOBAL(uint8_t, 0x0081d38e);
    c.ebx = (c.ebx & 0xffff0000u) | 0x4016u;
    c.ecx = (c.ecx & 0xffffff00u) | 2u;
    gp4::call_regs(0x0054dad5, c);

    out = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi));
    const uint8_t sep2 = GP4_GLOBAL(uint8_t, 0x0082974d);
    *out = sep2;
    c.edi += 1u;
    c.eax = (c.eax & 0xffffff00u) | sep2;

    c.eax = GP4_GLOBAL(uint8_t, 0x0081d38d);
    c.ebx = (c.ebx & 0xffff0000u) | 0x4016u;
    c.ecx = (c.ecx & 0xffffff00u) | 2u;
    gp4::call_regs(0x0054dad5, c);

    gp4::call_regs(0x0054d798, c);
    *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi)) = 0u;

    *r = c;
}
GP4_IMPL(0x0052b0ea, FUN_0052b0ea, "regs(eax:u32{0x0c000000,0x0c3b3b63,0x0b0a0905,0,0x0d050509,0x17ffff00,0x0c0a0a00,0x05090a00,0x0b3c6400,0x18633c00,0xffffffff,0x0c636363,0x0c050009,0x0d3b3b00}, ebx:u32, ecx:u32, edx:u32, ebp:u32, edi:ptr[0x200]:bytes) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846; gfields={0x00829752:u8{=0,0,1}}")
