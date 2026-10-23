#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bae70_Entry { uint8_t Unknown00[0xc]; int32_t Value0c; uint8_t Unknown10[0x10]; };
struct Unknown_005bae70 { uint8_t Unknown00[8]; Unknown_005bae70_Entry* Slot08[4]; uint8_t Unknown18[0xe8]; };
#pragma pack(pop)

// Looks up the pointer in slot `index` of the table at +8 and returns the dword at +0xc of
// the entry it designates; 0 when the slot is null (`ret 4`).
// FUNCTION: GP4 0x005bae70
int32_t __fastcall FUN_005bae70(Unknown_005bae70* self, void* /*edx*/, int32_t index) {
    Unknown_005bae70_Entry* entry = *(Unknown_005bae70_Entry**)((uint8_t*)self + 8 + index * 4);
    if (entry != nullptr) {
        return entry->Value0c;
    }
    return 0;
}
GP4_IMPL(0x005bae70, FUN_005bae70, "thiscall(ptr[0x20]:{8*4/4:nptr[0x20]:bytes}, i32[0..3]) -> i32")
