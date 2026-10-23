#include <gp4/gp4.h>
#include <gp4/flags.h>

// 22 slots of 0x1c bytes at 0x00b1b8d8: +0 id (nonzero = used), +0x17 rank byte, +0x18 sort key.
#pragma pack(push, 1)
struct Slot_00b1b8d8 {
    uint32_t Id00;
    uint8_t Unknown04[0x13];
    uint8_t Rank17;
    uint32_t Key18;
};
#pragma pack(pop)
static_assert(sizeof(Slot_00b1b8d8) == 0x1c, "slot size");

// Ranks the used slots by ascending sort key. Every used slot first gets rank 0xff; then, once per
// used slot (the count from 0x005419ea), the not yet ranked used slot with the smallest key (the first
// one on a tie; the key 0xffffffff never qualifies) is given the next rank 0, 1, 2, ... held in the
// byte [0x83088b] (the best key and slot are kept in [0x83088c] / [0x830890]). Then, when this
// machine's id [0xb1bb40] equals the host id (0x00541a0a), 0x00541d06 looks its slot up and its rank
// goes to [0x66707c]. eax/ebx/ecx/edx are pushed and popped; the flags are those of the last compare.
// FUNCTION: GP4 0x00541b03
void __cdecl FUN_00541b03(gp4::Regs* r) {
    Slot_00b1b8d8* const table = GP4_ARRAY(Slot_00b1b8d8, 0x00b1b8d8);

    for (uint32_t i = 0; i < 0x16u; ++i) {
        if (table[i].Id00 != 0u) {
            table[i].Rank17 = 0xffu;
        }
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(0u));
    gp4::call_regs(0x005419ea, c);

    uint32_t rounds = c.eax;
    GP4_GLOBAL(uint8_t, 0x0083088b) = 0;
    do {
        GP4_GLOBAL(uint32_t, 0x0083088c) = 0xffffffffu;
        GP4_GLOBAL(uint32_t, 0x00830890) = 0u;
        for (uint32_t i = 0; i < 0x16u; ++i) {
            if (table[i].Id00 != 0u && table[i].Rank17 == 0xffu && table[i].Key18 < GP4_GLOBAL(uint32_t, 0x0083088c)) {
                GP4_GLOBAL(uint32_t, 0x0083088c) = table[i].Key18;
                GP4_GLOBAL(uint32_t, 0x00830890) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&table[i]));
            }
        }
        Slot_00b1b8d8* const best = reinterpret_cast<Slot_00b1b8d8*>(static_cast<uintptr_t>(GP4_GLOBAL(uint32_t, 0x00830890)));
        if (best != nullptr) {
            best->Rank17 = GP4_GLOBAL(uint8_t, 0x0083088b);
        }
        GP4_GLOBAL(uint8_t, 0x0083088b) = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0083088b) + 1u);
        --rounds;
    } while (rounds != 0u);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(0u));
    gp4::call_regs(0x00541a0a, c);
    if ((c.eflags & gp4::flags::ZF) != 0u) {
        c.eax = GP4_GLOBAL(uint32_t, 0x00b1bb40);
        gp4::call_regs(0x00541d06, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        if (c.eax != 0u) {
            GP4_GLOBAL(uint32_t, 0x0066707c) = reinterpret_cast<const Slot_00b1b8d8*>(static_cast<uintptr_t>(c.eax))->Rank17;
        }
    }
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00541b03, FUN_00541b03, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a+host_00b1bb40; gfields={0x00b1b8f0*22/0x1c:u32{=0,1,2,2,3,0xffffffff,0x80000000,0x7fffffff}}")
