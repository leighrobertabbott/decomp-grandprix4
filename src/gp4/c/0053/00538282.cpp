#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sets up the hot-lap buffers from the two buffer records at 0x008299f8 and 0x00829a20 (flag byte
// +0xd: bit 0x80 = the buffer exists, bit 0x40 = on disk; pointer +0x14, length +0x10). A missing
// first buffer stores 0x14 in [0x0081ea24] and tail-jumps to the handler pointer [0x008334d7].
// Otherwise the first buffer goes to 0x00829c44 (start), 0x00829c4c (length) and 0x00829c48 (end);
// without the second buffer "vb hotlap uses ram only" is logged, with it its start/length/end go to
// 0x00829c5c / 0x00829c64 / 0x00829c60, the mode byte [0x00829c68] becomes 2 and "vb hotlap uses
// disk+ram" is logged (the empty routine 0x0054e232 is called for a buffer not marked as on disk).
// The pushfd/pushal pairs restore everything but the flags the log write leaves.
// FUNCTION: GP4 0x00538282
void __cdecl FUN_00538282(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    const uint32_t first = 0x008299f8u;
    c.esi = first;
    const uint32_t firstFlags = GP4_FIELD(uint8_t, first, 0xd);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(firstFlags & 0x80u));
    if ((firstFlags & 0x80u) == 0u) {
        GP4_GLOBAL(uint32_t, 0x0081ea24) = 0x14u;
        gp4::call_regs(GP4_GLOBAL(uint32_t, 0x008334d7), c);
        *r = c;
        return;
    }

    uint32_t eax = GP4_FIELD(uint32_t, first, 0x14);
    GP4_GLOBAL(uint32_t, 0x00829c44) = eax;
    eax = GP4_FIELD(uint32_t, first, 0x10);
    GP4_GLOBAL(uint32_t, 0x00829c4c) = eax;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(eax, GP4_GLOBAL(uint32_t, 0x00829c44)));
    eax += GP4_GLOBAL(uint32_t, 0x00829c44);
    GP4_GLOBAL(uint32_t, 0x00829c48) = eax;
    c.eax = eax;

    const uint32_t second = 0x00829a20u;
    c.esi = second;
    const uint32_t secondFlags = GP4_FIELD(uint8_t, second, 0xd);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(secondFlags & 0x80u));
    if ((secondFlags & 0x80u) == 0u) {
        gp4::Regs w = c;
        w.esi = 0x00829c8fu;
        gp4::call_regs(0x005373bf, w);
        c.eflags = w.eflags;
        *r = c;
        return;
    }

    eax = GP4_FIELD(uint32_t, second, 0x14);
    GP4_GLOBAL(uint32_t, 0x00829c5c) = eax;
    eax = GP4_FIELD(uint32_t, second, 0x10);
    GP4_GLOBAL(uint32_t, 0x00829c64) = eax;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(eax, GP4_GLOBAL(uint32_t, 0x00829c5c)));
    eax += GP4_GLOBAL(uint32_t, 0x00829c5c);
    GP4_GLOBAL(uint32_t, 0x00829c60) = eax;
    c.eax = eax;

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(secondFlags & 0x40u));
    if ((secondFlags & 0x40u) == 0u) {
        gp4::Regs e = c;
        e.esi = 0x005382e8u;
        gp4::call_regs(0x0054e232, e);
    }
    GP4_GLOBAL(uint8_t, 0x00829c68) = 2u;

    gp4::Regs w = c;
    w.esi = 0x00829c75u;
    gp4::call_regs(0x005373bf, w);
    c.eflags = w.eflags;
    *r = c;
}
GP4_IMPL(0x00538282, FUN_00538282, "regs(eax:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); gfields={0x008334d7:u32{=0x0054e232}, 0x00829a05:u8{=0,0x40,0x80,0xc0,0x80,0xc0}, 0x00829a08:u32, 0x00829a0c:u32, 0x00829a2d:u8{=0,0x40,0x80,0xc0}, 0x00829a30:u32, 0x00829a34:u32, 0x00829777:u8{=0,1,2,2}, 0x00829778:u8{=0xff,0xff,0}, 0x00829779:u8{=0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}}")
