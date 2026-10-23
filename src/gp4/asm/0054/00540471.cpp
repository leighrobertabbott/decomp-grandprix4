#include <gp4/gp4.h>

// Copies the packet [0x00830010] (length [0x00830014]) to edi with `rep movsb` (direction flag
// clear): esi and edi end past the copied bytes and ecx is zero. Flags are untouched.
// FUNCTION: GP4 0x00540471
void __cdecl FUN_00540471(gp4::Regs* r) {
    const uint8_t* src = GP4_GLOBAL(const uint8_t*, 0x00830010);
    uint32_t count = GP4_GLOBAL(uint32_t, 0x00830014);
    uint8_t* dst = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->edi));

    for (; count != 0u; --count) {
        *dst = *src;
        ++dst;
        ++src;
    }

    r->esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(src));
    r->edi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(dst));
    r->ecx = 0u;
}
GP4_IMPL(0x00540471, FUN_00540471, "regs(edi:ptr[0x242]:bytes) -> (ecx, esi, edi); globals=layout=pkt_00830010")
