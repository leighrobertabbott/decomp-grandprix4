#include <gp4/gp4.h>
#include <gp4/flags.h>

// Snapshots the selected car record (esi = [0x00679d2c]) into the shot globals: the qword of 0x004045d3
// into 0x00934df0/0x00934df4, the triple of 0x00402f8a (eax, edx, ecx) into 0x00934de8, 0x00934df8 and
// the word 0x00934e88, and the three dwords again into 0x00954184, 0x00954188 and 0x0095418c. The three
// words 0x00954190/92/94 are then built: with [0x0095416a] == 1 from 0x00679b5e + [0x00954182],
// 0x00679b90 and 0x00891510; otherwise from 0x00934de8 + [0x00954180], the record word +0xe and
// 0x006f2c08 + 0x00891510 (16-bit adds). The high word of the dword +0x3c goes to 0x00954032 and the
// result word of 0x00409a47 to 0x00876f1e. eax, ecx, edx come back from the callee chain; the flags are
// those of the last callee (the moves keep them).
// FUNCTION: GP4 0x0051af69
void __cdecl FUN_0051af69(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t record = GP4_GLOBAL(uint32_t, 0x00679d2c);
    c.esi = record;

    gp4::call_regs(0x004045d3, c);
    GP4_GLOBAL(uint32_t, 0x00934df0) = c.eax;
    GP4_GLOBAL(uint32_t, 0x00934df4) = c.edx;

    gp4::call_regs(0x00402f8a, c);
    GP4_GLOBAL(uint32_t, 0x00934de8) = c.eax;
    GP4_GLOBAL(uint32_t, 0x00934df8) = c.edx;
    GP4_GLOBAL(uint16_t, 0x00934e88) = static_cast<uint16_t>(c.ecx);

    GP4_GLOBAL(uint32_t, 0x00954184) = GP4_GLOBAL(uint32_t, 0x00934df0);
    GP4_GLOBAL(uint32_t, 0x00954188) = GP4_GLOBAL(uint32_t, 0x00934df8);
    GP4_GLOBAL(uint32_t, 0x0095418c) = GP4_GLOBAL(uint32_t, 0x00934df4);

    if (GP4_GLOBAL(uint8_t, 0x0095416a) != 1u) {
        GP4_GLOBAL(uint16_t, 0x00954190) =
            static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x00934de8) + GP4_GLOBAL(uint16_t, 0x00954180));
        GP4_GLOBAL(uint16_t, 0x00954192) = GP4_FIELD(uint16_t, record, 0xe);
        GP4_GLOBAL(uint16_t, 0x00954194) =
            static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x006f2c08) + GP4_GLOBAL(uint16_t, 0x00891510));
    } else {
        GP4_GLOBAL(uint16_t, 0x00954190) =
            static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x00679b5e) + GP4_GLOBAL(uint16_t, 0x00954182));
        GP4_GLOBAL(uint16_t, 0x00954192) = GP4_GLOBAL(uint16_t, 0x00679b90);
        GP4_GLOBAL(uint16_t, 0x00954194) = GP4_GLOBAL(uint16_t, 0x00891510);
    }

    const int32_t shifted = GP4_FIELD(int32_t, record, 0x3c) >> 16;
    c.eax = static_cast<uint32_t>(shifted);
    GP4_GLOBAL(uint16_t, 0x00954032) = static_cast<uint16_t>(shifted);

    gp4::call_regs(0x00409a47, c);
    GP4_GLOBAL(uint16_t, 0x00876f1e) = static_cast<uint16_t>(c.eax);

    r->eax = c.eax;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0051af69, FUN_0051af69, "regs() -> (eax, ecx, edx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00679d2c:ptr[0x430]:bytes}")
