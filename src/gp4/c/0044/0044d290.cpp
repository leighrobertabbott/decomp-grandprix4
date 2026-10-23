#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_0044d290_Pending {  // 8 bytes
    int32_t Value;
    uint8_t Index;
    uint8_t Unknown05[3];
};

struct Unknown_0044d290 {
    uint8_t Unknown00[0x34];
    int32_t Current34[0x100];
    int8_t Flags434[0x140];
    uint8_t Slot574[0x100];
    Unknown_0044d290_Pending Pending674[0x100];
    uint8_t Count0e74;
};
#pragma pack(pop)

// Queues an update for slot `index`: when the slot already has a pending entry (Slot574[index] != 0xff) its
// value is overwritten; otherwise, if the slot's flag byte at +0x434 is negative or the current value at
// +0x34 differs from `value`, a new pending entry (index, value) is appended and the slot points to it.
// Returns 0.
// FUNCTION: GP4 0x0044d290
int32_t __fastcall FUN_0044d290(Unknown_0044d290* self, void* /*edx*/, int32_t index, int32_t value) {
    uint8_t slot = self->Slot574[index];
    if (slot == 0xff) {
        if (self->Flags434[index] < 0 || self->Current34[index] != value) {
            self->Slot574[index] = self->Count0e74;
            self->Pending674[self->Count0e74].Index = static_cast<uint8_t>(index);
            self->Pending674[self->Count0e74].Value = value;
            self->Count0e74 = self->Count0e74 + 1;
        }
        return 0;
    }
    self->Pending674[slot].Value = value;
    return 0;
}
GP4_IMPL(0x0044d290, FUN_0044d290,
         "thiscall(ptr[0xe80]:{0x34*8/4:i32{=0,1,2}, 0x434*8/1:u8, 0x574*8/1:u8{0xff,0xff,0,1,2}, 0xe74:u8}, i32{=0,1,2,3,4,5,6,7}, i32{=0,1,2}) -> i32")
