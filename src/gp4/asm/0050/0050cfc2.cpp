#include <gp4/gp4.h>
#include <gp4/flags.h>

// Hand-written routine (pushal/popal wrapper 0x0051f2ca): fills the eight dwords at eax. With the
// word 0x009e21ba = 0xffff, or when the helper 0x0050cf72 finds no entry for 0x009e239c (CF set), all
// eight are cleared. Otherwise, for each of the four input dwords v at eax: q = ((v >> 8) *
// [0x0073d198] + 0x2000) >> 16; dword k becomes byte [ebx + q + 0x20] - 0x12 (0 outside 0..0x3f),
// where ebx is the table entry [0x6975ec + [0x9e21ba]] plus ((word [edi+0x1a] ^ 0x3f) & 0x3f) * 0x400;
// dword k+4 becomes 0x10 - byte [edi' + byte [edi' + 0x10000 + d] + [0x9e7d94]] when the low byte
// of d = q*4 + 0xc0 - [0x948b58] is negative, else 0 (edi' = the helper's new edi).
// FUNCTION: GP4 0x0050cfc2
void __cdecl FUN_0050cfc2(gp4::Regs* r) {
    using namespace gp4::flags;
    int32_t* const out = reinterpret_cast<int32_t*>(static_cast<uintptr_t>(r->eax));
    r->esi = r->eax;
    const uint32_t index = GP4_GLOBAL(uint16_t, 0x009e21ba);
    r->edx = index;
    if (index == 0xffffu) {
        r->eflags = merge(r->eflags, sub32(index, 0xffffu));
    } else {
        uint8_t* rec = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->edi));
        const uint32_t ax = (r->eax & 0xffff0000u) | static_cast<uint16_t>(GP4_FIELD(uint16_t, rec, 0x1a) ^ 0x3fu);
        const uint32_t off = (ax & 0x3fu) << 10;
        const uint32_t base = GP4_FIELD(uint32_t, GP4_ARRAY(uint8_t, 0x006975ec), index);
        r->eax = off;
        r->ebx = base + off;
        r->eflags = merge(r->eflags, add32(base, off));

        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        gp4::call_regs(0x0050cf72, c);
        r->eax = c.eax;
        r->edx = c.edx;
        r->edi = c.edi;
        r->eflags = c.eflags;
        if ((c.eflags & CF) == 0u) {
            const uint8_t* table = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(r->ebx));
            const uint32_t data = r->edi;
            uint32_t eax = 0;
            uint32_t edx = 0;
            for (int k = 0; k < 4; k++) {
                const int64_t product = static_cast<int64_t>(out[k] >> 8) * GP4_GLOBAL(int32_t, 0x0073d198);
                const uint32_t q = static_cast<uint32_t>((static_cast<uint64_t>(product) + 0x2000u) >> 16);
                edx = q * 4u + 0xc0u;
                const uint32_t slot = q + 0x20u;
                out[k] = slot < 0x40u ? static_cast<int32_t>(table[slot]) - 0x12 : 0;
                edx -= GP4_GLOBAL(uint32_t, 0x00948b58);
                if (static_cast<int8_t>(edx & 0xffu) < 0) {
                    const uint32_t b = *reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(edx + data + 0x10000u));
                    const uint32_t a = b + GP4_GLOBAL(uint32_t, 0x009e7d94);
                    eax = 0x10u - *reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(a + data));
                } else {
                    eax = 0;
                }
                out[k + 4] = static_cast<int32_t>(eax);
            }
            r->eax = eax;
            r->edx = edx;
            r->ecx = 0;
            r->esi = r->esi + 16u;
            r->eflags = merge(r->eflags, dec32(1u, add32(r->esi - 4u, 4u)));
            return;
        }
    }
    r->eax = 0;
    for (int k = 0; k < 8; k++)
        out[k] = 0;
}
GP4_IMPL(0x0050cfc2, FUN_0050cfc2, "regs(eax:ptr[0x20]:i32[-12288..12288], edi:ptr[0x180]:i16[-64..64]) -> (eax, ebx, ecx, edx, esi, edi, cf, pf, af, zf, sf, of); gfields={0x009e21ba:u16{=0,4,0xffff}, 0x009e239c:u16{=0,4,0xffff}, 0x006975ec*2/4:ptr[0x10800]:bytes, 0x00697609*2/4:i8[-3..0], 0x0073d198:i32[32768..65536]}")
