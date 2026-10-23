#include <gp4/gp4.h>
#include <gp4/flags.h>

// Hand-written routine (pushal/popal wrapper, called from 0x0050e938): accumulates a 0x2000-byte
// block of 256 x 8 dwords into the buffer at edi. With the word 0x009e21b6 = 0xffff, or the word
// 0x009e21c2 = 0xffff, nothing is written. Otherwise the source is the table entry
// [0x6975ec + [0x9e21b6]] plus ((word [ebx+0x1a] ^ 7) & 7) * 0x2000, and every dword d of the
// destination becomes d + ((src * 33) & [0x0050d174]). The second entry [0x6975ec + [0x9e21c2]]
// is only walked (ebx += 0x20 per row): the original sets ebp = 0 before testing it, so its add/sub
// blend loops (0x0050d349, 0x0050d39b; exempt blocks) are unreachable. popal restores every register; the flags
// left are those of the last writer.
// FUNCTION: GP4 0x0050d221
void __cdecl FUN_0050d221(gp4::Regs* r) {
    using namespace gp4::flags;
    const uint32_t first = GP4_GLOBAL(uint16_t, 0x009e21b6);
    if (first == 0xffffu) {
        r->eflags = merge(r->eflags, sub32(first, 0xffffu));
        return;
    }
    uint8_t* rec = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->ebx));
    const uint32_t bank = (static_cast<uint32_t>(GP4_FIELD(uint16_t, rec, 0x1a)) ^ 7u) & 7u;
    uint8_t* tables = GP4_ARRAY(uint8_t, 0x006975ec);
    const uint32_t* src = reinterpret_cast<const uint32_t*>(
        static_cast<uintptr_t>(GP4_FIELD(uint32_t, tables, first) + (bank << 13)));

    const uint32_t second = GP4_GLOBAL(uint16_t, 0x009e21c2);
    if (second == 0xffffu) {
        r->eflags = merge(r->eflags, sub16(second, 0xffffu));
        return;
    }
    uint32_t other = GP4_FIELD(uint32_t, tables, second);

    const uint32_t mask = GP4_GLOBAL(uint32_t, 0x0050d174);
    uint32_t* dst = reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(r->edi));
    for (int row = 0; row < 256; row++) {
        for (int k = 0; k < 8; k++)
            dst[k] += (src[k] * 33u) & mask;
        src += 8;
        dst += 8;
        other += 0x20u;
    }
    r->eflags = merge(r->eflags, dec32(1u, add32(other - 0x20u, 0x20u)));
}
GP4_IMPL(0x0050d221, FUN_0050d221, "regs(ebx:ptr[0x20], edi:ptr[0x2000]) -> (cf, pf, af, zf, sf, of); gfields={0x009e21b6:u16{=0,4,0xffff}, 0x009e21c2:u16{=0,4,0xffff}, 0x006975ec*2/4:ptr[0x10000]:bytes}")
