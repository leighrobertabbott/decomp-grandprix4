#include <gp4/gp4.h>

extern "C" void __cdecl __debugbreak(void);

// A 0x20-byte texture record: the block passed in eax holds [count] of them after a 4-byte header,
// and they are copied into the arena at [0x6975dc] (0x6975ec + k*0x20).
#pragma pack(push, 1)
struct Unknown_Rec20 {
    uint32_t Unknown00;
    uint16_t Unknown04;
    uint16_t Unknown06;
    uint8_t Unknown08[4];
    uint32_t Unknown0C;
    uint16_t Unknown10;
    uint16_t Id12;
    uint16_t Flags14;
    uint8_t Unknown16;
    uint8_t Unknown17;
    uint8_t Unknown18[2];
    uint16_t Flags1A;
    uint8_t Unknown1C[4];
};
#pragma pack(pop)

// FUNCTION: GP4 0x0051c058
// pushal/popal loader of a texture block (eax): word +0 = record count -> [0x96a368], word +2 = row
// count -> [0x96a374], then the 0x20-byte records. [0x9658fc] = the records, [0x965900]/[0x965904]
// keep the old [0x6975e0]/[0x6975dc]; 0x51c007 measures the stream. Each record (ids 0x121..0x123
// whose slot is taken are moved up by 0x5ac in the source) is copied to the arena cursor (past
// 0x6b35ec hangs), bytes +0x18..+0x1d cleared unless +0x14 has 0x1000, its id (< 0x700, else int3)
// gets the slot word 0x9e1b20[id] = arena offset (an occupied slot first calls the empty 0x5ae990),
// and two mode bytes 0x9e3720/0x9e3e20[id] are derived from +0x16/+0x17 and bit 0 of +0x14. Then,
// unless the first arena record has 0x2000 in +0x1a (0x51c3ae, empty), 0x51c292 packs the records and
// [0x96a374] 0x100-byte rows are appended at [0x6975e0]; 0x51c48d, 0x51c659 run, [0x96a370] grows by
// the count and 0x51c5fd runs. popal restores every GPR: the flags are 0x51c5fd's.
void __cdecl FUN_0051c058(gp4::Regs* r) {
    uint8_t* block = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->eax));
    GP4_GLOBAL(uint32_t, 0x0096a368) = *reinterpret_cast<const uint16_t*>(block);
    GP4_GLOBAL(uint32_t, 0x0096a374) = *reinterpret_cast<const uint16_t*>(block + 2);
    uint8_t* src = block + 4;
    GP4_GLOBAL(uint32_t, 0x009658fc) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(src));
    GP4_GLOBAL(uint32_t, 0x00965900) = GP4_GLOBAL(uint32_t, 0x006975e0);
    GP4_GLOBAL(uint32_t, 0x00965904) = GP4_GLOBAL(uint32_t, 0x006975dc);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(src));
    gp4::call_regs(0x0051c007, c);

    uint16_t* const slots = GP4_ARRAY(uint16_t, 0x009e1b20);
    uint32_t dst = GP4_GLOBAL(uint32_t, 0x006975dc);
    uint32_t index = 0u;
    do {
        Unknown_Rec20* in = reinterpret_cast<Unknown_Rec20*>(src);
        const uint32_t raw = in->Id12;
        if (raw >= 0x121u && raw <= 0x123u && slots[raw] != 0xffffu) {
            in->Id12 = static_cast<uint16_t>(raw + 0x5acu);
        }
        if (dst + 0x20u > 0x006b35ecu) {
            for (;;) {
            }
        }
        uint8_t* out = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(dst));
        for (uint32_t n = 0x20u; n != 0u; --n) {
            *out++ = *src++;
        }
        Unknown_Rec20* rec = reinterpret_cast<Unknown_Rec20*>(static_cast<uintptr_t>(dst));
        if ((rec->Flags14 & 0x1000u) == 0u) {
            uint8_t* z = rec->Unknown18;
            for (uint32_t n = 6u; n != 0u; --n) {
                *z++ = 0u;
            }
        }
        const uint32_t offset = dst - 0x006975ecu;
        const uint32_t id = rec->Id12;
        GP4_GLOBAL(uint16_t, 0x009679a4) = static_cast<uint16_t>(id);
        if (id >= 0x700u) {
            __debugbreak();
        }
        if (slots[id] != 0xffffu) {
            GP4_GLOBAL(uint32_t, 0x00a69878) = 0u;
            GP4_GLOBAL(uint32_t, 0x00a6987c) = GP4_GLOBAL(uint32_t, 0x00965994);
            gp4::Regs e = c;
            e.eax = offset;
            gp4::call_regs(0x005ae990, e);
        }
        slots[id] = static_cast<uint16_t>(offset);
        GP4_GLOBAL(uint16_t, 0x009679c2) = rec->Flags1A;
        GP4_GLOBAL(uint16_t, 0x009679c0) = rec->Flags14;

        uint8_t mode = rec->Unknown16;
        if (mode == 0u || mode == 0xffu) {
            mode = rec->Unknown17;
            if (mode < 2u) {
                mode = 2u;
            }
        }
        if ((rec->Flags14 & 1u) != 0u) {
            mode = 1u;
        } else if (mode == 1u) {
            mode = 2u;
        }
        GP4_ARRAY(uint8_t, 0x009e3720)[id] = mode;

        uint8_t mode2 = rec->Unknown17;
        if ((rec->Flags14 & 1u) != 0u) {
            mode2 = 1u;
        } else if (mode2 == 1u) {
            mode2 = 2u;
        }
        GP4_ARRAY(uint8_t, 0x009e3e20)[id] = mode2;

        dst += 0x20u;
        ++index;
    } while (index != GP4_GLOBAL(uint32_t, 0x0096a368));

    if ((GP4_FIELD(uint16_t, GP4_GLOBAL(uint32_t, 0x006975dc), 0x1a) & 0x2000u) != 0u) {
        gp4::cdecl_<0x0051c3ae, void>();
    } else {
        gp4::call_regs(0x0051c292, c);
        const uint8_t* rows = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(GP4_GLOBAL(uint32_t, 0x0096590c)));
        const uint32_t to = GP4_GLOBAL(uint32_t, 0x006975e0);
        uint32_t n = GP4_GLOBAL(uint32_t, 0x0096a374) << 8;
        const uint32_t limit = GP4_GLOBAL(uint32_t, 0x007a8e36) + GP4_GLOBAL(uint32_t, 0x007a8e3a);
        if (n + to > limit) {
            for (;;) {
            }
        }
        uint8_t* o = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(to));
        for (; n != 0u; --n) {
            *o++ = *rows++;
        }
        GP4_GLOBAL(uint32_t, 0x006975e0) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(o));
    }
    gp4::call_regs(0x0051c48d, c);
    gp4::call_regs(0x0051c659, c);
    GP4_GLOBAL(uint32_t, 0x0096a370) += GP4_GLOBAL(uint32_t, 0x0096a368);
    gp4::call_regs(0x0051c5fd, c);
    r->eflags = c.eflags;
}
GP4_IMPL(0x0051c058, FUN_0051c058, "regs(eax:ptr[0x3100]:{*bytes, 0:u16[1..8], 2:u16[0..15], 0xa*8/0x20:u16[1..0x400], 0x10*8/0x20:u32[0..0x400], 0x14*8/0x20:u16[0..0x100], 0x16*8/0x20:u16{=0x120,0x121,0x122,0x123,0x124,0,1,0x6ff,0x6cd,0x6ce}, 0x18*8/0x20:u16{=0,1,0x1000,0x1001,0x80,0x81,4,0x40,0x1080,0x1004,0x84,0xffff}, 0x1a*8/0x20:u8{=0,0xff,1,2,3}, 0x1b*8/0x20:u8{=0,1,2,3,0xff}, 0x1e*8/0x20:u16{=0,4,0x20,0x2000,0x2004,0x2020,0xffdb,0xdfdb,0x8000}}) -> (cf, pf, af, zf, sf, of); gfields={0x006975dc:u32{=0x6975ec,0x69760c,0x6976ec,0x69baec,0x6a74ec}, 0x006975e0:ptr[0x4000]:bytes, 0x007a8e36:u32[0..0x20000000], 0x007a8e3a:u32{=0x21003000,0x40000000,0x7fffffff}, 0x009e1b1c:u8{=0x0a,0x0a,0,9,0xff}, 0x009e1628*8/4:u32, 0x00965994:u32, 0x0096a370:u32, 0x009e1b20*0x700/2:u16{=0xffff,0xffff,0,0x20,0x1234}}")
