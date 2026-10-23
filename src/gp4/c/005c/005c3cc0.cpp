#include <gp4/gp4.h>
#include <gp4/x87.h>

#pragma pack(push, 1)
struct Item_005c3cc0 {
    uint8_t Unknown00[0xc];
    float Value0c;
    float Value10;
    uint8_t Unknown14[0xd4];
    const Item_005c3cc0* Next0e8;
    uint8_t Unknown0ec[0x14];
};
struct Unknown_005c3cc0 {
    uint8_t Unknown00[0xc];
    float Max0c;
    const Item_005c3cc0* Head10;
    uint8_t Unknown14[0xec];
};
#pragma pack(pop)

// Sets the float at +0xc to the largest (Value10 + Value0c) over the linked list of items at +0x10 (next pointer at
// +0xe8), starting from 0; each sum is compared at full precision and stored as a float.
// FUNCTION: GP4 0x005c3cc0
void __fastcall FUN_005c3cc0(Unknown_005c3cc0* self, void* /*edx*/) {
    using namespace gp4::x87;
    self->Max0c = 0.0f;
    for (const Item_005c3cc0* item = self->Head10; item != nullptr; item = item->Next0e8) {
        const Ext sum = ext_f32(item->Value10) + ext_f32(item->Value0c);
        if ((fcom(sum, ext_f32(self->Max0c)) & 0x4100u) == 0) {
            self->Max0c = narrow_f32(sum);
        }
    }
}
GP4_IMPL(0x005c3cc0, FUN_005c3cc0, "thiscall(ptr[0x20]:{0x10:nptr[0xf0]:{0xc:f32[-4..4], 0x10:f32[-4..4], 0xe8:nptr[0xf0]:{0xc:f32[-4..4], 0x10:f32[-4..4], 0xe8:nptr[0xf0]:{0xc:f32[-4..4], 0x10:f32[-4..4]}}}}) -> void")
