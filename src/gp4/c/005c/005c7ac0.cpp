#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c7ac0 {
    int32_t Capacity00;
    uint8_t* Items04;
    uint8_t Unknown08[4];
    int32_t Head0c;
    int32_t Count10;
};
#pragma pack(pop)

// Pops the next element (0x14 bytes each) from a ring of Capacity00 elements: returns its address, advances the head
// (wrapping to 0 at the capacity) and decrements the count at +0x10; returns 0 when the count is not positive.
// FUNCTION: GP4 0x005c7ac0
uint8_t* __fastcall FUN_005c7ac0(Unknown_005c7ac0* self, void* /*edx*/) {
    uint8_t* result = nullptr;
    int32_t count = self->Count10;
    if (count > 0) {
        int32_t head = self->Head0c;
        int32_t next = head + 1;
        self->Head0c = next;
        result = self->Items04 + head * 0x14;
        if (next == self->Capacity00) {
            self->Head0c = 0;
        }
        self->Count10 = count - 1;
    }
    return result;
}
GP4_IMPL(0x005c7ac0, FUN_005c7ac0, "thiscall(ptr[0x20]:{0:i32{=1,2,3}, 4:u32, 0xc:i32{=0,1,2}, 0x10:i32[-1..5]}) -> i32")
