#include <gp4/gp4.h>
#include <gp4/flags.h>

// Copies the 0x20-byte texture records of the static table at 0x007a88dc (ended by a record whose
// first dword is -1) one after the other to the cursor [0x006975dc], advancing it by 0x20 each time.
// For every copy, offset = cursor - 0x006975ec (its low word is stored) and index = the word at +0x12
// of the copy: the word table 0x009e1b20 (index * 2) receives the offset, the byte tables 0x009e3720
// and 0x009e3e20 (index) receive the copy's bytes +0x16 and +0x17. When the flag [0x007ad869] is set,
// the circuit map position (0x0040c4c3, stored with the circuit number [0x007ad894] in 0x00a69878 /
// 0x00a6987c) is passed to the stub 0x004aa530 (always 1) first, which stores the offset at the plain
// index, and the tables are then filled at index + 0x700; with the flag clear the stub is called
// with [0x00a69878] = the circuit number only. The routine is a `pushal ... popal` pair: every register
// is restored and the flags are those of the final `cmp dword [esi], -1` that found the terminator.
// FUNCTION: GP4 0x0051c3af
void __cdecl FUN_0051c3af(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    uint32_t src = 0x007a88dcu;
    while (GP4_GLOBAL(uint32_t, src) != 0xffffffffu) {
        const uint32_t dest = GP4_GLOBAL(uint32_t, 0x006975dc);
        for (uint32_t i = 0; i < 0x20u; ++i) {
            GP4_FIELD(uint8_t, dest, i) = GP4_FIELD(uint8_t, src, i);
        }
        src += 0x20u;

        const uint16_t offset = static_cast<uint16_t>(dest - 0x006975ecu);
        uint32_t index = GP4_FIELD(uint16_t, dest, 0x12);
        if (GP4_GLOBAL(uint8_t, 0x007ad869) != 0u) {
            GP4_GLOBAL(uint32_t, 0x00a69878) = GP4_GLOBAL(uint32_t, 0x007ad894);
            gp4::Regs w = c;
            gp4::call_regs(0x0040c4c3, w);
            GP4_GLOBAL(uint32_t, 0x00a69878) = w.eax;
            GP4_GLOBAL(uint32_t, 0x00a6987c) = w.edx;
            const int32_t found = gp4::cdecl_<0x004aa530, int32_t>();
            if (found != 0) {
                GP4_FIELD(uint16_t, 0x009e1b20u + index * 2u, 0) = offset;
            }
            index += 0x700u;
        }
        if (GP4_GLOBAL(uint8_t, 0x007ad869) == 0u) {
            GP4_GLOBAL(uint32_t, 0x00a69878) = GP4_GLOBAL(uint32_t, 0x007ad894);
            gp4::cdecl_<0x004aa530, int32_t>();
        }
        GP4_FIELD(uint16_t, 0x009e1b20u + index * 2u, 0) = offset;
        GP4_FIELD(uint8_t, 0x009e3720u + index, 0) = GP4_FIELD(uint8_t, dest, 0x16);
        GP4_FIELD(uint8_t, 0x009e3e20u + index, 0) = GP4_FIELD(uint8_t, dest, 0x17);
        GP4_GLOBAL(uint32_t, 0x006975dc) = GP4_GLOBAL(uint32_t, 0x006975dc) + 0x20u;
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(0xffffffffu, 0xffffffffu));
}
GP4_IMPL(0x0051c3af, FUN_0051c3af, "regs() -> (cf, pf, af, zf, sf, of); globals=layout=map_0062aca4; gfields={0x006975dc:ptr[0x4000]:bytes, 0x007ad869:u8{=0,1}, 0x007ad894:u32[0..16]}")
