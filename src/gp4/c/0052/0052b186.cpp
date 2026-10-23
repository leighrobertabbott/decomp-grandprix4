#include <gp4/gp4.h>
#include <gp4/flags.h>

// Command-line / option text parser: clears the error byte [0x0081d420], skips blanks (0x0052b302) and,
// while the character under esi is at least ' ' and no error is pending, looks the word up in the
// keyword table at 0x0081d478 (0x0052b2c0: 8-byte entries, +0 the handler, +4 the keyword string; the
// word start is kept at [0x0081d410]). An unknown word runs the error text routine 0x0052b242. A known
// word is entry (eax - 0x0081d478) / 8: its bit in the seen mask [0x0081d418] being set means a
// duplicate (error text 0x0052b28a), else the bit is set, the entry's handler [entry] is called, blanks
// are skipped again and, when the verbose byte [0x0081d421] is set, a log line is built in 0x00823100
// (token copy 0x0052b35a, the text at 0x0081d5fe, then the empty sink 0x0054e232) inside pushal/popal.
// On exit, if the verbose byte is set, [0x0081d420] = 0xff; the flags are those of the final
// `cmp byte [0x0081d421], 0`. The `cmp ecx, 0 / je` before the idiv can never be taken (ecx is 8).
// FUNCTION: GP4 0x0052b186
void __cdecl FUN_0052b186(gp4::Regs* r) {
    GP4_GLOBAL(uint8_t, 0x0081d420) = 0u;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    gp4::call_regs(0x0052b302, c);

    for (;;) {
        const uint8_t ch = *reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(c.esi));
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(ch, 0x20u));
        if (ch < 0x20u) {
            break;
        }
        const uint8_t failed = GP4_GLOBAL(uint8_t, 0x0081d420);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(failed, 0u));
        if (failed != 0u) {
            break;
        }

        GP4_GLOBAL(uint32_t, 0x0081d410) = c.esi;
        c.edx = 0x0081d478u;
        gp4::call_regs(0x0052b2c0, c);
        if ((c.eflags & gp4::CF) != 0u) {
            gp4::call_regs(0x0052b242, c);
            continue;
        }

        const uint32_t entry = c.edx;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0x0081d478u));
        const int32_t index = static_cast<int32_t>(c.eax - 0x0081d478u) / 8;
        c.ecx = static_cast<uint32_t>(index);
        const uint32_t bit = 1u << (c.ecx & 31u);
        c.eax = bit;
        c.edx = entry;

        const uint32_t seen = GP4_GLOBAL(uint32_t, 0x0081d418);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(seen & bit));
        if ((seen & bit) != 0u) {
            gp4::call_regs(0x0052b28a, c);
            continue;
        }

        GP4_GLOBAL(uint32_t, 0x0081d418) = seen | bit;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(seen | bit));
        gp4::call_regs(GP4_FIELD(uint32_t, entry, 0), c);
        gp4::call_regs(0x0052b302, c);

        const uint8_t verbose = GP4_GLOBAL(uint8_t, 0x0081d421);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(verbose, 0u));
        if (verbose != 0u) {
            gp4::Regs d = c;
            d.edi = 0x00823100u;
            d.esi = GP4_GLOBAL(uint32_t, 0x0081d410);
            gp4::call_regs(0x0052b35a, d);
            d.esi = 0x0081d5feu;
            gp4::call_regs(0x0054d7c0, d);
            d.esi = 0x00823100u;
            gp4::call_regs(0x0054e232, d);
            c.eflags = d.eflags;
        }
    }

    const uint8_t verbose = GP4_GLOBAL(uint8_t, 0x0081d421);
    if (verbose != 0u) {
        GP4_GLOBAL(uint8_t, 0x0081d420) = 0xffu;
    }
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(verbose, 0u));
    *r = c;
}
GP4_IMPL(0x0052b186, FUN_0052b186, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:ptr[0x80]:u8{0x61,0x62,0x63,0x61,0x62,0x63,0x20,0x20,0,0x0d,0x3a}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=script_all_00835846; gfields={0x0081d418:u32{0,0,1,2,4,8,0x10,0x1f}, 0x0081d421:u8{0,1}, 0x0081d478:u32{=0x515b65,0x52b302,0x52b310}, 0x0081d47c:ptr[8]:layout=kw_0052b2c0, 0x0081d480*4/8:u32{=0x515b65,0x52b302,0x52b310,0}, 0x0081d484*4/8:ptr[8]:layout=kw_0052b2c0, 0x0081d4a0:u32{=0}, 0x0081d5f9*64/1:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}}")
