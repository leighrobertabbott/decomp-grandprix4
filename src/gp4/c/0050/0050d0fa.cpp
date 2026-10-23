#include <gp4/gp4.h>
#include <gp4/flags.h>

// Hand-written pushal/popal routine (called from 0x0050e321 with ebx = a record, edi = destination). Reads the
// word at 0x009e21ba as a byte offset into the pointer table at 0x006975ec; 0xffff means nothing to draw.
// Otherwise the source is that table entry plus ((word [ebx+0x1a] ^ 0x3f) & 0x3f) * 0x400. Four rows of 32
// words are translated through the byte table at 0x00948b70 (each source byte minus 0x12): every source
// word (b0, b1) becomes the dword t[b1] t[b1] t[b0] t[b0] (high byte first) at edi; after each row edi skips
// 0x80 bytes and the source 0xc0 bytes. popal restores every register; the flags left are those of the last
// writer (cmp edx,0xffff, or the final dec ebp whose CF comes from the last add esi,0xc0).
static __declspec(noinline) uint32_t LoadWord(const uint16_t* base, uint32_t index) {
    return base[index];
}

// FUNCTION: GP4 0x0050d0fa
void __cdecl FUN_0050d0fa(gp4::Regs* r) {
    using namespace gp4::flags;
    const uint32_t entry = LoadWord(GP4_ARRAY(const uint16_t, 0x009e1b20), 0x34d);
    if (entry == 0xffffu) {
        r->eflags = merge(r->eflags, sub32(entry, 0xffffu));
        return;
    }
    uint8_t* tables = GP4_ARRAY(uint8_t, 0x006975ec);
    uint8_t* record = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->ebx));
    const uint32_t select = (static_cast<uint32_t>(GP4_FIELD(uint16_t, record, 0x1a)) ^ 0x3fu) & 0x3fu;
    uint32_t source = GP4_FIELD(uint32_t, tables, entry) + (select << 10);
    uint32_t* dest = reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(r->edi));
    const uint8_t* xlat = GP4_ARRAY(const uint8_t, 0x00948b70);
    uint32_t last = 0;
    for (int row = 0; row < 4; row++) {
        const uint8_t* src = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(source));
        for (int k = 0; k < 32; k++) {
            const uint32_t hi = xlat[static_cast<uint8_t>(src[1] - 0x12)];
            const uint32_t lo = xlat[static_cast<uint8_t>(src[0] - 0x12)];
            *dest++ = (hi << 24) | (hi << 16) | (lo << 8) | lo;
            src += 2;
        }
        dest += 0x20;
        last = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(src));
        source = last + 0xc0u;
    }
    r->eflags = merge(r->eflags, dec32(1u, add32(last, 0xc0u)));
}
GP4_IMPL(0x0050d0fa, FUN_0050d0fa, "regs(ebx:ptr[0x20], edi:ptr[0x400]) -> (cf, pf, af, zf, sf, of); gfields={0x009e21ba:u16{=0,4,0xffff}, 0x006975ec*2/4:ptr[0x10000]:bytes}")
