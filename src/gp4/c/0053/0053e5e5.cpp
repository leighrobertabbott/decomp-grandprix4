#include <gp4/gp4.h>
#include <gp4/flags.h>

// Spreads the 64-bit mask edx:eax over the item list that starts at the node esi (pushal/popal wrapper, every register
// is restored). The menu control lookup 0x004fd3f0 (stdcall: node, eax, edx) runs first. Then each following node
// (link at +0, the walk ends at a null link or at the list head 0x00838c94) takes the next mask bit, lowest first:
// a set bit sets bit 3 of its flag byte (+0x1f), a clear bit clears it. The flags are those of the last
// `or esi, esi` (null link) or `cmp esi, 0x838c94` (list head) that ended the walk.
// FUNCTION: GP4 0x0053e5e5
void __cdecl FUN_0053e5e5(gp4::Regs* r) {
    uint32_t node = r->esi;
    uint32_t low = r->eax;
    uint32_t high = r->edx;
    gp4::stdcall_<0x004fd3f0, uint32_t>(node, low, high);
    uint32_t arith;
    for (;;) {
        node = GP4_FIELD(uint32_t, node, 0);
        arith = gp4::flags::logic32(node);
        if (node == 0u) {
            break;
        }
        arith = gp4::flags::sub32(node, 0x00838c94u);
        if (node == 0x00838c94u) {
            break;
        }
        const uint32_t bit = low & 1u;
        low = (low >> 1) | ((high & 1u) << 31);
        high = high >> 1;
        if (bit != 0u) {
            GP4_FIELD(uint8_t, node, 0x1f) = static_cast<uint8_t>(GP4_FIELD(uint8_t, node, 0x1f) | 8u);
        } else {
            GP4_FIELD(uint8_t, node, 0x1f) = static_cast<uint8_t>(GP4_FIELD(uint8_t, node, 0x1f) & 0xf7u);
        }
    }
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x0053e5e5, FUN_0053e5e5, "regs(eax:u32, edx:u32, esi:ptr[0x28]:layout=snode1_0053e56a) -> (cf, pf, af, zf, sf, of); globals=layout=session_004fd1a0")
