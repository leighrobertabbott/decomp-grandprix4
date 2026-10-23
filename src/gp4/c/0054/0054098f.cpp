#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws one row of the slot list (the slot table 0x00b1b8d8, 0x1c-byte slots): the n-th used slot
// (n = [0x00830810], 0x00541d5a) is remembered in [0x00830814]; the text cursor goes to x =
// [0x00830018] + 4, the colour is 0x1f1f when the slot's first dword equals [0x00b1bb40] (else 0x7fff) and the
// slot's name (slot + 4) is drawn; text 0x84b follows when the dword is [0x00b1bb40], 0x84a when it is
// [0x00ae6b64]. At x = [0x00830018] + 0xf4 the dword is looked up (0x00541d8d); a hit prints, via the
// table scan 0x00540ab9 (edx = matches, edi = last index), text 0x81a (no match), the name from
// the table at 0x007c2b3c (stride 0x18, entry (byte [0x007c2a48 + edi] & 0x3f) - 1) for exactly one match, or the
// match count and text 0x81b; at x = [0x00830018] + 0x1b4 text 0x884 (+ the slot byte +0x15 unless +0x14 is 1)
// follows. The cursor is then advanced by (0, 0x10) (0x0054cc0a). ecx is saved and restored; every other
// register and the flags are what the callees leave.
// FUNCTION: GP4 0x0054098f
void __cdecl FUN_0054098f(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    const uint32_t savedEcx = c.ecx;

    const uint32_t base = GP4_GLOBAL(uint32_t, 0x00830018);
    c.ebx = base + 4u;
    gp4::call_regs(0x0054cbca, c);
    c.eax = GP4_GLOBAL(uint32_t, 0x00830810);
    gp4::call_regs(0x00541d5a, c);
    if ((c.eflags & gp4::flags::CF) == 0u) {
        const uint32_t slot = c.eax;
        GP4_GLOBAL(uint32_t, 0x00830814) = slot;
        c.eax = GP4_FIELD(uint32_t, slot, 0);
        c.eax = (c.eax == GP4_GLOBAL(uint32_t, 0x00b1bb40)) ? 0x1f1fu : 0x7fffu;
        gp4::call_regs(0x0054cc96, c);

        c.eax = GP4_GLOBAL(uint32_t, 0x00830814) + 4u;
        c.esi = c.eax;
        gp4::call_regs(0x0054d211, c);

        c.eax = GP4_FIELD(uint32_t, GP4_GLOBAL(uint32_t, 0x00830814), 0);
        if (c.eax == GP4_GLOBAL(uint32_t, 0x00b1bb40)) {
            c.esi = 0x84bu;
            gp4::call_regs(0x0054d1a2, c);
        } else if (c.eax == GP4_GLOBAL(uint32_t, 0x00ae6b64)) {
            c.esi = 0x84au;
            gp4::call_regs(0x0054d1a2, c);
        }

        c.ebx = base + 0xf4u;
        gp4::call_regs(0x0054cbca, c);
        c.eax = GP4_FIELD(uint32_t, GP4_GLOBAL(uint32_t, 0x00830814), 0);
        gp4::call_regs(0x00541d8d, c);
        if (c.eax != 0xffffffffu) {
            gp4::call_regs(0x00540ab9, c);
            if (c.edx < 1u) {
                c.esi = 0x81au;
                gp4::call_regs(0x0054d1a2, c);
            } else if (c.edx > 1u) {
                c.eax = c.edx;
                c.ebx &= ~0xff00u;
                gp4::call_regs(0x0054d969, c);
                c.esi = 0x81bu;
                gp4::call_regs(0x0054d1a2, c);
            } else {
                const uint32_t kind = GP4_FIELD(uint8_t, c.edi + 0x007c2a48u, 0) & 0x3fu;
                c.eax = (kind - 1u) * 0x18u + 0x007c2b3cu;
                c.esi = c.eax;
                gp4::call_regs(0x0054d211, c);
            }

            c.ebx = base + 0x1b4u;
            gp4::call_regs(0x0054cbca, c);
            c.eax = GP4_GLOBAL(uint32_t, 0x00830814);
            if (GP4_FIELD(uint8_t, c.eax, 0x14) == 1u) {
                c.esi = 0x884u;
            } else {
                c.eax = GP4_FIELD(uint8_t, c.eax, 0x15);
                c.eax += 0x884u;
                c.esi = c.eax;
            }
            gp4::call_regs(0x0054d1a2, c);
        }
    }

    c.ebx = 0u;
    c.eax = 0x10u;
    gp4::call_regs(0x0054cc0a, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = savedEcx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x0054098f, FUN_0054098f, "regs(ecx:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a+kind_00541cdb+slotsel_00540884+host_00b1bb40+script_all_00835846+textout_0054d211+log_004fd730; gfields={0x00830810:u32[0..24], 0x007c2a1c*22/1:u8[0..21], 0x007c2a48*22/1:u8}")
