#include <gp4/gp4.h>
#include <gp4/flags.h>

// Selects the "vb datalogging" mode from the buffer record at 0x00829a48 (flag byte +0xd: bit 0x80 =
// the buffer exists, bit 0x40 = it lives on disk; buffer pointer +0x14, length +0x10). Without bit
// 0x80 only "vb datalogging not available" is logged. Otherwise the buffer range [pointer,
// pointer + length) goes to [0x00829ba4] / [0x00829ba8], the mode byte [0x00829ba3] becomes 1 (RAM) or
// 2 (disk), the matching line is logged and the debug fill 0x00537f02 runs. The log writes sit in
// `pushal ... popal` pairs, so only their flags survive; esi = 0x00829a48 and eax = the end pointer
// before the fill.
// FUNCTION: GP4 0x00537e90
void __cdecl FUN_00537e90(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    const uint32_t record = 0x00829a48u;
    c.esi = record;
    const uint32_t flags = GP4_FIELD(uint8_t, record, 0xd);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(flags & 0x80u));
    if ((flags & 0x80u) == 0u) {
        gp4::Regs w = c;
        w.esi = 0x00829c1du;
        gp4::call_regs(0x005373bf, w);
        c.eflags = w.eflags;
        *r = c;
        return;
    }
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(flags & 0x40u));
    const bool disk = (flags & 0x40u) != 0u;

    uint32_t end = GP4_FIELD(uint32_t, record, 0x14);
    GP4_GLOBAL(uint32_t, 0x00829ba4) = end;
    const uint32_t length = GP4_FIELD(uint32_t, record, 0x10);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(end, length));
    end += length;
    GP4_GLOBAL(uint32_t, 0x00829ba8) = end;
    GP4_GLOBAL(uint8_t, 0x00829ba3) = disk ? 2u : 1u;
    c.eax = end;

    gp4::Regs w = c;
    w.esi = disk ? 0x00829c02u : 0x00829be8u;
    gp4::call_regs(0x005373bf, w);
    c.eflags = w.eflags;

    gp4::call_regs(0x00537f02, c);
    *r = c;
}
GP4_IMPL(0x00537e90, FUN_00537e90, "regs(eax:u32, ecx:u32, edi:u32) -> (eax, ecx, esi, edi, cf, pf, af, zf, sf, of); gfields={0x00829a55:u8{=0,0x40,0x80,0xc0}, 0x00829a58:u32[0..0x40], 0x00829a5c:ptr[0x80]:bytes, 0x00829777:u8{=0,1,2,2}, 0x00829778:u8{=0xff,0xff,0}, 0x00829779:u8{=0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}}")
