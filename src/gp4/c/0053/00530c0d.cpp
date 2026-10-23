#include <gp4/gp4.h>
#include <gp4/flags.h>

// Walks the three 0x3c-byte device records at 0x00827160 (ebx = record, ecx = remaining count; both are
// saved on entry and restored on exit). A record whose byte +5 is 1 is handed (ebx, ecx) to 0x00530c2d,
// which leaves the other registers and the flags as it likes. The flags on return are those of the
// final `dec ecx` (CF kept from the last `add ebx, 0x3c`).
// FUNCTION: GP4 0x00530c0d
void __cdecl FUN_00530c0d(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    const uint32_t savedEbx = r->ebx;
    const uint32_t savedEcx = r->ecx;
    c.ebx = 0x00827160u;
    c.ecx = 3u;
    do {
        uint8_t* const record = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.ebx));
        if (GP4_FIELD(uint8_t, record, 5) == 1u) {
            gp4::call_regs(0x00530c2d, c);
        }
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 0x3cu));
        c.ebx += 0x3cu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.ecx, c.eflags));
        c.ecx -= 1u;
    } while (c.ecx != 0u);
    *r = c;
    r->ebx = savedEbx;
    r->ecx = savedEcx;
}
GP4_IMPL(0x00530c0d, FUN_00530c0d, "regs() -> (eax, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00827165*3/0x3c:u8{=0,1,5}}")
