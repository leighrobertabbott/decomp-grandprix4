#include <gp4/gp4.h>
#include <gp4/flags.h>

// Hand-written pushal/popal routine (ebx = a record, edi = destination). Reads the word at 0x009e21ba
// as a byte offset into the pointer table at 0x006975ec; 0xffff means nothing to do. Otherwise the
// source is that table entry plus ((word [ebx+0x1a] ^ 0x3f) & 0x3f) * 0x400: 16 dwords, each reduced
// by 0x12121212 and then passed byte by byte through the translation table at 0x00948b70, stored at edi.
// popal restores every register; the flags left are those of `cmp edx,0xffff` (nothing to do) or of the
// last `ror eax,8` (CF = bit 31 of the result, OF = bit 31 xor bit 30; ZF/PF from the preceding
// `xor edx,edx`).
static __declspec(noinline) uint32_t LoadWord(const uint16_t* base, uint32_t index) {
    return base[index];
}

// FUNCTION: GP4 0x0050d083
void __cdecl FUN_0050d083(gp4::Regs* r) {
    using namespace gp4::flags;
    const uint32_t entry = LoadWord(GP4_ARRAY(const uint16_t, 0x009e1b20), 0x34d);
    if (entry == 0xffffu) {
        r->eflags = merge(r->eflags, sub32(entry, 0xffffu));
        return;
    }
    uint8_t* tables = GP4_ARRAY(uint8_t, 0x006975ec);
    uint8_t* record = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->ebx));
    const uint32_t select = (static_cast<uint32_t>(GP4_FIELD(uint16_t, record, 0x1a)) ^ 0x3fu) & 0x3fu;
    const uint32_t* src = reinterpret_cast<const uint32_t*>(
        static_cast<uintptr_t>(GP4_FIELD(uint32_t, tables, entry) + (select << 10)));
    uint32_t* dest = reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(r->edi));
    const uint8_t* xlat = GP4_ARRAY(const uint8_t, 0x00948b70);
    uint32_t value = 0;
    for (int k = 0; k < 16; k++) {
        const uint32_t v = *src++ - 0x12121212u;
        value = static_cast<uint32_t>(xlat[v & 0xffu]) | (static_cast<uint32_t>(xlat[(v >> 8) & 0xffu]) << 8) |
                (static_cast<uint32_t>(xlat[(v >> 16) & 0xffu]) << 16) |
                (static_cast<uint32_t>(xlat[v >> 24]) << 24);
        *dest++ = value;
    }
    const uint32_t cf = (value >> 31) & 1u;
    const uint32_t of = ((value >> 31) ^ (value >> 30)) & 1u;
    r->eflags = merge(r->eflags, logic32(0u) | (cf ? CF : 0u) | (of ? OF : 0u));
}
GP4_IMPL(0x0050d083, FUN_0050d083, "regs(ebx:ptr[0x20], edi:ptr[0x48]) -> (cf, pf, af, zf, sf, of); gfields={0x009e21ba:u16{=0,4,0xffff}, 0x006975ec*2/4:ptr[0x10000]:bytes}")
