#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b90c0_Entry { uint8_t Unknown00[8]; int32_t Value08; uint8_t Unknown0c[0x14]; };
struct Unknown_005b90c0 { uint8_t Unknown00[0x4c]; Unknown_005b90c0_Entry* Slot4c[4]; uint8_t Unknown5c[0xa4]; };
#pragma pack(pop)

// Looks up the pointer in slot `index` of the table at +0x4c and returns the dword at +8 of
// the entry it designates; 0 when the slot is null (`ret 4`).
// FUNCTION: GP4 0x005b90c0
int32_t __fastcall FUN_005b90c0(Unknown_005b90c0* self, void* /*edx*/, int32_t index) {
    Unknown_005b90c0_Entry* entry = *(Unknown_005b90c0_Entry**)((uint8_t*)self + 0x4c + index * 4);
    if (entry != nullptr) {
        return entry->Value08;
    }
    return 0;
}
GP4_IMPL(0x005b90c0, FUN_005b90c0, "thiscall(ptr[0x60]:{0x4c*4/4:nptr[0x20]:bytes}, i32[0..3]) -> i32")
