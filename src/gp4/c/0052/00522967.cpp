#include <gp4/gp4.h>
#include <gp4/flags.h>

// Builds the order list's sort words and sorts the car-code list by them (pushal/popal wrapper). After the list is
// packed (0x00520054) and copied to 0x00675958 (0x00522bb8), one signed word per list byte is stored through the
// pointer [0x008914f8]: base = 0x4000 for a byte with bit 7 clear and 0 for a byte with bit 7 set (a pair of
// driver slots in the "special" state, 0x00522d18 / 0x00520023, swaps the two cases); when [0x007ad8a0] is 1 (and
// the slot predicates do not apply) the base is 0x004086bc(byte) - 0x4000 for a flagged byte. The word is
// 0x004086e4(base) + base. The words are then bubble-sorted, descending (signed), with the list bytes swapped in
// step, until a pass makes no swap. popal restores every register; the flags are those of the final `test bl, 0xff`
// with bl = 0.
// FUNCTION: GP4 0x00522967
void __cdecl FUN_00522967(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x00520054, c);
    gp4::call_regs(0x00522bb8, c);

    c.edi = GP4_GLOBAL(uint32_t, 0x008914f8);
    c.ebx = 0x00675958u;
    c.ecx = GP4_GLOBAL(uint32_t, 0x0066d8ec);
    do {
        gp4::call_regs(0x00522d18, c);
        bool flagged = false;
        if ((c.eflags & gp4::flags::CF) == 0u) {
            gp4::call_regs(0x00520023, c);
            flagged = (c.eflags & gp4::flags::CF) != 0u;
        }

        const uint8_t entry = GP4_FIELD(uint8_t, c.ebx, 0);
        if (flagged) {
            c.eax = 0x4000u;
            if ((entry & 0x80u) == 0u) {
                c.eax = 0u;
            }
        } else {
            const uint16_t mode = GP4_GLOBAL(uint16_t, 0x007ad8a0);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(mode, 1u));
            if (mode == 1u) {
                c.eax = (c.eax & 0xffffff00u) | entry;
                gp4::call_regs(0x004086bc, c);
            } else {
                c.eax = 0x4000u;
            }
            if ((entry & 0x80u) != 0u) {
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0x4000u));
                c.eax -= 0x4000u;
            }
        }

        const uint32_t base = c.eax;
        gp4::call_regs(0x004086e4, c);
        c.edx = base;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, base));
        c.eax += base;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 1u));
        c.ebx += 1u;
        *reinterpret_cast<uint16_t*>(static_cast<uintptr_t>(c.edi)) = static_cast<uint16_t>(c.eax);
        c.edi += 2u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.ecx, c.eflags));
        c.ecx -= 1u;
    } while (c.ecx != 0u);

    uint8_t* const list = GP4_ARRAY(uint8_t, 0x00675958);
    const uint32_t last = GP4_GLOBAL(uint32_t, 0x0066d8ec) - 1u;
    bool swapped;
    do {
        swapped = false;
        int16_t* const words = GP4_GLOBAL(int16_t*, 0x008914f8);
        for (uint32_t i = 0u; i != last; ++i) {
            const int16_t left = words[i];
            const int16_t right = words[i + 1u];
            if (left < right) {
                words[i] = right;
                words[i + 1u] = left;
                const uint8_t held = list[i];
                list[i] = list[i + 1u];
                list[i + 1u] = held;
                swapped = true;
            }
        }
    } while (swapped);

    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(0u));
}
GP4_IMPL(0x00522967, FUN_00522967, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=neg22_00520023+carno_0066ff6c+state_0042595c+state_0066d8c0; gfields={0x008914f8:u32{=0x0071f9a4}, 0x007ad8a0:u16{=0,1,1,2}, 0x007c2a74*22/1:u8{=0,1,1,1}, 0x007c2e74:u8{0,1}, 0x007c2a48*22/1:u8{=0,0,0,0,0,0,0,0x80,0xc0,0x40,0x7f}}")
