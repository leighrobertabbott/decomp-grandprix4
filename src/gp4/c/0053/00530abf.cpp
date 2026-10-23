#include <gp4/gp4.h>
#include <gp4/flags.h>

// Walks the three 0x3c-byte records at 0x827160. A record whose byte +5 is 4, 1 or 3 is handed (in ebx)
// to 0x00530b39, which fills its slot bytes and ids and keeps every register (ecx, the loop counter,
// included). On return ebx = the end of the table (0x827214), ecx = 0, and the flags are those of the
// final `dec ecx` (1 -> 0) with CF from the preceding `add ebx, 0x3c`.
// FUNCTION: GP4 0x00530abf
void __cdecl FUN_00530abf(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    uint32_t record = 0x00827160u;
    uint32_t arith = 0u;
    uint32_t remaining = 3u;
    do {
        const uint8_t kind = GP4_FIELD(uint8_t, reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(record)), 5);
        if (kind == 4u || kind == 1u || kind == 3u) {
            c.ebx = record;
            c.ecx = remaining;
            gp4::call_regs(0x00530b39, c);
        }
        arith = gp4::flags::add32(record, 0x3cu);
        record += 0x3cu;
        remaining -= 1u;
    } while (remaining != 0u);
    r->ebx = record;
    r->ecx = 0u;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::dec32(1u, arith));
}
GP4_IMPL(0x00530abf, FUN_00530abf, "regs() -> (ebx, ecx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00827160*3/0x3c:u32{=0,1,2,3}, 0x00827165*3/0x3c:u8{=0,1,2,3,4}, 0x0082731b*4/4:ptr[0x20]:u32[0..63], 0x0066b9d0*64/0x24:u8{=0,1}}")
