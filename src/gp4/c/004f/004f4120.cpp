#include <gp4/gp4.h>
#include <gp4/flags.h>

#pragma pack(push, 1)
struct Entry20_004f4120 {
    uint8_t Unknown00[0xc];
    uint8_t Flag0c;
    uint8_t Unknown0d[0x13];
};
struct Entry18_004f4120 {
    uint8_t Unknown00[0xc];
    uint8_t Flag0c;
    uint8_t Unknown0d[0xb];
};
struct Unknown_004f4120 {
    uint8_t Unknown00[0x18];
    int32_t* Indices18;
    uint8_t Unknown1c[0x634];
    Entry20_004f4120* Table650;
    Entry18_004f4120* Table654;
};
#pragma pack(pop)

// True (in al) when, for the item chosen through the index table at +0x18, byte +0xc of its 0x20-byte
// record (table at +0x650) is set and byte +0xc of its 0x18-byte record (table at +0x654) is clear.
// Only al is written (the upper bits of eax stay the caller's), ecx ends as the second table when the
// first flag is set, edx as item (or item*3 on that path), and the flags are those of the last
// `test bl, bl`.
// FUNCTION: GP4 0x004f4120
void __cdecl FUN_004f4120(gp4::Regs* r, int32_t group) {
    Unknown_004f4120* self = reinterpret_cast<Unknown_004f4120*>(r->ecx);
    const uint32_t item = static_cast<uint32_t>(self->Indices18[group]);
    uint32_t result = 0;
    const uint32_t first = self->Table650[item].Flag0c;
    r->edx = item;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(first));
    if (first != 0) {
        r->ecx = reinterpret_cast<uint32_t>(self->Table654);
        r->edx = item * 3u;
        const uint32_t second = self->Table654[item].Flag0c;
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(second));
        if (second == 0) {
            result = 1;
        }
    }
    r->eax = (r->eax & 0xffffff00u) | result;
}
GP4_IMPL(0x004f4120, FUN_004f4120, "regs(eax:u32, ecx:ptr[0x658]:layout=rec_004f4120, arg0:i32[0..7]) -> (eax, ecx, edx, cf, pf, af, zf, sf, of); pop=4")
