#include <gp4/gp4.h>
#include <gp4/flags.h>

// Spawns the effects of a car-like owner (esi) when the effect mask [0x00866e14] has bit 4 set and the owner
// word +0x40 has bit 12 clear: with bit 6 of the byte +0x87 the effect record 5 is spawned by 0x0055278a
// (eax = 5), then with bit 5 of the same byte 0x00553784 spawns record 0xb or 1. Registers and flags carry
// from one call to the next, so they come back as the last test or call left them.
// FUNCTION: GP4 0x00553854
void __cdecl FUN_00553854(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    const uint32_t first = GP4_FIELD(uint8_t, c.esi, 0x87);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(first & 0x40u));
    if ((first & 0x40u) != 0u) {
        const uint32_t word = GP4_FIELD(uint32_t, c.esi, 0x40);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(word & 0x1000u));
        if ((word & 0x1000u) == 0u) {
            const uint32_t mask = GP4_GLOBAL(uint32_t, 0x00866e14);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(mask & 0x10u));
            if ((mask & 0x10u) != 0u) {
                c.eax = 5u;
                gp4::call_regs(0x0055278a, c);
            }
        }
    }

    const uint32_t second = GP4_FIELD(uint8_t, c.esi, 0x87);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(second & 0x20u));
    if ((second & 0x20u) != 0u) {
        const uint32_t word = GP4_FIELD(uint32_t, c.esi, 0x40);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(word & 0x1000u));
        if ((word & 0x1000u) == 0u) {
            const uint32_t mask = GP4_GLOBAL(uint32_t, 0x00866e14);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(mask & 0x10u));
            if ((mask & 0x10u) != 0u) {
                gp4::call_regs(0x00553784, c);
            }
        }
    }

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00553854, FUN_00553854, "regs(esi:ptr[0xe0]:layout=fxowner_0055278a) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=tbl_00854460+trackgeo_008943a0+tbl_00868598+state_0040705f+state_00407af6+state_0040759e+trackfar_008943a0+state_00406b0a+ring_00406ac7+bounds_00406a57+ring_00405a12+links_00405a12+pit_00406dbb+segflag_004381ab+w6_008943a0+fx_00866248; gfields={0x00866e14:u32{=0,0x10,0x30,0x1f,0x11}}")
