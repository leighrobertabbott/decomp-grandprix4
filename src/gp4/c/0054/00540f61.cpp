#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item chain: [0x0082fd34] points at a header whose first dword is the first item; every item starts with
// the link to the next one (0 ends the chain). The dword at +0x12 is the item's draw code, the byte at +0x1f its
// flag bits (0x20 = alternate, 0x40 = refreshed).
#pragma pack(push, 1)
struct Item_0082fd34 {
    Item_0082fd34* Next00;
    uint8_t Unknown04[0xe];
    uint32_t Code12;
    uint8_t Unknown16[9];
    uint8_t Flags1F;
};
#pragma pack(pop)

static inline void Commit(gp4::Regs* r, const gp4::Regs& c, uint32_t flags) {
    r->eax = c.eax;
    r->ebx = c.ebx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->eflags = gp4::flags::merge(r->eflags, flags);
}

// Picks the draw code of the first "mode" item (0x812 / 0x813 / 0x92b) and of the first "player" item
// (0x80e / 0x810) of the chain and marks them refreshed (flag 0x40). Hand-written register use: eax, ebx, edx and
// esi are scratch (the callees keep ebx/ecx/edx), no register is saved. The final flags are those of the last
// flag writer: the first compare, the `or esi, esi` that ends the second walk, or the `or [esi+0x1f], 0x40`.
// FUNCTION: GP4 0x00540f61
void __cdecl FUN_00540f61(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t header = GP4_GLOBAL(uint32_t, 0x0082fd34);
    if (header == 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(header, 0u));
        return;
    }

    for (Item_0082fd34* item = GP4_FIELD(Item_0082fd34*, header, 0); item != nullptr; item = item->Next00) {
        if (item->Code12 == 0x812u || item->Code12 == 0x813u || item->Code12 == 0x92bu) {
            c.ebx = 0x812u;
            c.eax = GP4_GLOBAL(uint32_t, 0x0083059f);
            if (c.eax != GP4_GLOBAL(uint32_t, 0x008305a3)) {
                GP4_GLOBAL(uint8_t, 0x0082fd5f) = 0xffu;
                c.eax = GP4_GLOBAL(uint32_t, 0x0081e5bc) & 0xfu;
                if (c.eax < 8u) {
                    c.ebx = (item->Flags1F & 0x20u) != 0u ? 0x92bu : 0x813u;
                }
            }
            item->Code12 = c.ebx;
            item->Flags1F = static_cast<uint8_t>(item->Flags1F | 0x40u);
            break;
        }
    }

    for (Item_0082fd34* item = GP4_FIELD(Item_0082fd34*, GP4_GLOBAL(uint32_t, 0x0082fd34), 0); item != nullptr;
         item = item->Next00) {
        if (item->Code12 == 0x80eu || item->Code12 == 0x810u) {
            c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(item));
            c.ebx = 0x80eu;
            c.eax = GP4_GLOBAL(uint32_t, 0x00b1bb40);
            gp4::call_regs(0x00541d06, c);
            if (c.eax != 0u && GP4_FIELD(uint8_t, c.eax, 0x14) != 1u) {
                c.eax = 1u;
                gp4::call_regs(0x00541cdb, c);
                c.edx = 0x3fu;
                if (c.eax == 1u) {
                    c.edx >>= 2;
                }
                gp4::call_regs(0x005419ea, c);
                if (c.eax > 1u) {
                    GP4_GLOBAL(uint8_t, 0x0082fd5f) = 0xffu;
                    c.eax = GP4_GLOBAL(uint32_t, 0x0081e5bc) & c.edx;
                    c.edx >>= 1;
                    if (c.eax < c.edx) {
                        c.ebx = 0x810u;
                    }
                }
            }
            item->Code12 = c.ebx;
            item->Flags1F = static_cast<uint8_t>(item->Flags1F | 0x40u);
            Commit(r, c, gp4::flags::logic8(item->Flags1F));
            return;
        }
    }

    c.esi = 0u;
    Commit(r, c, gp4::flags::logic32(0u));
}
GP4_IMPL(0x00540f61, FUN_00540f61, "regs(eax:u32, ebx:u32, edx:u32, esi:u32) -> (eax, ebx, edx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a+kind_00541cdb+slotsel_00540884+host_00b1bb40; gfields={0x0082fd34:nptr[0x10]:{0:nptr[0x28]:{0:nptr[0x28]:{0:nptr[0x28]:{0:u32{=0},0x12:u32{0x812,0x813,0x92b,0x80e,0x810},0x1f:u8},0x12:u32{0x812,0x813,0x92b,0x80e,0x810},0x1f:u8},0x12:u32{0x812,0x813,0x92b,0x80e,0x810},0x1f:u8}}, 0x0083059f:u32{=0,1}, 0x008305a3:u32{=0,1}, 0x00b1b8ec*22/0x1c:u8{=0,1,2}, 0x00b1bb40:u32{=0,0,1,0x1f1f,5}}")
