#include <gp4/gp4.h>
#include <gp4/flags.h>

// ebx = a 0x3c-byte record whose dword +0 selects a list of eight dword ids in the pointer table at
// 0x0082731b. For each slot k = 0..6 the id list[k] is tested with the table lookup 0x00504d30 (byte 0 of
// the 0x24-byte record in the table 0x0066b9d0); when it is nonzero, or else when list[k + 1] is, bit k is
// set in the byte +4 of the record and the accepted id is stored in the dword +0x14 + 4k.
// eax, ebx, ecx, edx and esi are saved and restored (push/pop); the flags are those of the closing
// `cmp ecx, 7` (always 7 - 7).
// FUNCTION: GP4 0x00530b39
void __cdecl FUN_00530b39(gp4::Regs* r) {
    uint8_t* const rec = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->ebx));
    const uint32_t* const list = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(
        *reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(0x0082731bu + GP4_FIELD(uint32_t, rec, 0) * 4u))));

    for (uint32_t k = 0u; k != 7u; ++k) {
        if (gp4::stdcall_<0x00504d30, int>(static_cast<int>(list[k])) != 0) {
            GP4_FIELD(uint8_t, rec, 4) = static_cast<uint8_t>(GP4_FIELD(uint8_t, rec, 4) | (1u << k));
            GP4_FIELD(uint32_t, rec, 0x14 + k * 4u) = list[k];
        } else if (gp4::stdcall_<0x00504d30, int>(static_cast<int>(list[k + 1u])) != 0) {
            GP4_FIELD(uint8_t, rec, 4) = static_cast<uint8_t>(GP4_FIELD(uint8_t, rec, 4) | (1u << k));
            GP4_FIELD(uint32_t, rec, 0x14 + k * 4u) = list[k + 1u];
        }
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(7u, 7u));
}
GP4_IMPL(0x00530b39, FUN_00530b39, "regs(ebx:ptr[0x40]:{0:u32[0..3], 4:u8, 0x14*7/4:u32}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0082731b*4/4:ptr[0x20]:u32[0..63], 0x0066b9d0*64/0x24:u8{=0,1}}")
