#include <gp4/gp4.h>
#include <gp4/flags.h>

// LZ compressor of the save-file packer (called by the compress-and-verify wrapper 0x00536b0b): packs the
// ecx bytes at esi into the buffer at edi. Globals: [0x829710] source start (also the base of the key
// records), [0x829714] source end, [0x829718] output start, [0x829720] output limit (start + length - 3),
// [0x829724] the current flag byte, [0x829728] its bit mask, [0x82971c] the output end.
// Keys (source addresses) live in a binary tree of 16-byte records at [0x829278] (cleared to -2 here;
// record ((key - base) & 0x1fff), +0 parent, +4 lower, +8 higher child; the head record 0x829700 holds
// the root at +8). The first byte is stored as a literal behind a zero flag byte. Then, while source
// remains: a full mask starts a new flag byte; the longest match (up to min(10, bytes left)) is searched
// along the tree path (repe cmpsb: lower -> +4, higher -> +8, an equal key ends the walk). A match of
// 3 or more is the word ((len - 3) << 13) | (distance - 1) with the mask bit set in the flag byte, else
// the byte is copied. Every position consumed is unlinked from its record slot (0x536fb3) and inserted
// (0x536ce9, ebp = the compare length). On success [0x82971c] = output end, ecx = output length and CF
// clear; when the output reaches the limit, CF is set (stc after `cmp edi, limit`).

static __declspec(noinline) uint32_t record_address(uint32_t index) {
    if (static_cast<int32_t>(index) < static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x00829710))) {
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(uint8_t, 0x00829700)));
    }
    return (((index - GP4_GLOBAL(uint32_t, 0x00829710)) & 0x1fffu) << 4) + GP4_GLOBAL(uint32_t, 0x00829278);
}

// FUNCTION: GP4 0x00536b33
void __cdecl FUN_00536b33(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint32_t length = r->ecx;
    uint32_t src = r->esi;
    uint32_t dst = r->edi;

    GP4_GLOBAL(uint32_t, 0x00829710) = src;
    GP4_GLOBAL(uint32_t, 0x00829714) = src + length;
    GP4_GLOBAL(uint32_t, 0x00829718) = dst;
    GP4_GLOBAL(uint32_t, 0x00829720) = dst + length - 3u;

    uint32_t* table = reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(GP4_GLOBAL(uint32_t, 0x00829278)));
    for (uint32_t i = 0u; i != 0x8000u; ++i) {
        table[i] = 0xfffffffeu;
    }

    GP4_GLOBAL(uint32_t, 0x00829724) = dst;
    GP4_FIELD(uint8_t, dst, 0) = 0u;
    dst += 1u;
    GP4_GLOBAL(uint8_t, 0x00829728) = 1u;
    GP4_GLOBAL(uint32_t, 0x00829708) = src;
    const uint32_t first = record_address(src);
    GP4_FIELD(uint32_t, first, 0) = 0xffffffffu;
    GP4_FIELD(uint32_t, first, 4) = 0xfffffffeu;
    GP4_FIELD(uint32_t, first, 8) = 0xfffffffeu;
    GP4_FIELD(uint8_t, dst, 0) = GP4_FIELD(uint8_t, src, 0);
    dst += 1u;
    src += 1u;

    c.eax = first;
    c.ebx = 0x00829700u;
    c.ecx = 0u;

    for (;;) {
        if (src >= GP4_GLOBAL(uint32_t, 0x00829714)) {
            break;
        }
        const uint32_t limit = GP4_GLOBAL(uint32_t, 0x00829720);
        if (dst >= limit) {
            c.esi = src;
            c.edi = dst;
            const uint32_t arith = (gp4::flags::sub32(dst, limit) & ~gp4::flags::CF) | gp4::flags::CF;
            c.eflags = gp4::flags::merge(c.eflags, arith);
            *r = c;
            return;
        }
        const uint8_t mask = GP4_GLOBAL(uint8_t, 0x00829728);
        GP4_GLOBAL(uint8_t, 0x00829728) = static_cast<uint8_t>(mask << 1);
        if ((mask & 0x80u) != 0u) {
            GP4_GLOBAL(uint32_t, 0x00829724) = dst;
            GP4_FIELD(uint8_t, dst, 0) = 0u;
            dst += 1u;
            GP4_GLOBAL(uint8_t, 0x00829728) = 1u;
        }

        const uint32_t end = GP4_GLOBAL(uint32_t, 0x00829714);
        c.ebp = end - src;
        if (static_cast<int32_t>(end) <= static_cast<int32_t>(src)) {   // sub ebp, esi; jle
            break;
        }
        if (c.ebp > 10u) {
            c.ebp = 10u;
        }
        const uint32_t span = c.ebp;

        // Longest match along the tree path.
        uint32_t best = 0u;
        uint32_t bestNode = c.ebx;
        uint32_t node = GP4_GLOBAL(uint32_t, 0x00829708);
        for (;;) {
            uint32_t left = span;
            int order = 0;
            const uint8_t* a = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(src));
            const uint8_t* b = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(node));
            while (left != 0u) {
                --left;
                const uint8_t x = *a++;
                const uint8_t y = *b++;
                if (x != y) {
                    order = (x < y) ? -1 : 1;
                    break;
                }
            }
            if (order == 0) {
                best = span - left;
                bestNode = node;
                break;
            }
            const uint32_t matched = span - (left + 1u);
            if (matched > best) {
                best = matched;
                bestNode = node;
            }
            const uint32_t record = record_address(node);
            node = GP4_FIELD(uint32_t, record, (order < 0) ? 4 : 8);
            if (node == 0xfffffffeu) {
                break;
            }
        }
        c.edx = best;
        c.ebx = bestNode;

        uint32_t count;
        if (best >= 3u) {
            const uint32_t token = ((best - 3u) << 13) | (src - bestNode - 1u);
            GP4_FIELD(uint16_t, dst, 0) = static_cast<uint16_t>(token);
            dst += 2u;
            const uint32_t flagByte = GP4_GLOBAL(uint32_t, 0x00829724);
            const uint8_t bit = GP4_GLOBAL(uint8_t, 0x00829728);
            GP4_FIELD(uint8_t, flagByte, 0) |= bit;
            c.eax = (token & 0xffffff00u) | bit;
            c.ebx = flagByte;
            count = best;
        } else {
            const uint8_t literal = GP4_FIELD(uint8_t, src, 0);
            GP4_FIELD(uint8_t, dst, 0) = literal;
            dst += 1u;
            c.eax = (c.eax & 0xffffff00u) | literal;
            count = 1u;
        }

        c.ecx = count;
        c.esi = src;
        c.edi = dst;
        do {
            c.eax = c.esi;
            gp4::call_regs(0x00536fb3, c);
            c.eax = c.esi;
            gp4::call_regs(0x00536ce9, c);
            c.esi += 1u;
            c.ecx -= 1u;
        } while (c.ecx != 0u);
        src = c.esi;
        dst = c.edi;
    }

    GP4_GLOBAL(uint32_t, 0x0082971c) = dst;
    const uint32_t start = GP4_GLOBAL(uint32_t, 0x00829718);
    c.ecx = dst - start;
    c.esi = src;
    c.edi = dst;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(dst, start) & ~gp4::flags::CF);
    *r = c;
}
GP4_IMPL(0x00536b33, FUN_00536b33, "regs(ecx:u32{=0,1,2,3,5,6,7,8,0xb,0xc,0x10,0x18,0x20,0x30,0x3f,0x40,0x40,0x40,0x80000000}, edx:u32, ebp:u32, esi:ptr[0x50]:u8{=0,0,0,1,2}, edi:ptr[0x100]:bytes) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00829278:ptr[0x20000]:bytes, 0x00829704:u32{=0xfffffffe}}")
