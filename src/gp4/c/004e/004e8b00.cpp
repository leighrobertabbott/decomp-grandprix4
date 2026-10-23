#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004e8b00 {
    int32_t Count00;
    int32_t Stride04;
    uint8_t Unknown08[4];
    uint8_t* Used0c;
    int32_t Base10;
};
#pragma pack(pop)

// Finds the first free slot of the pool (used-flag bytes at +0xc, slot count at +0): marks it used and returns
// Base10 + slot * Stride04; returns 0 when every slot is taken (or there are none).
// FUNCTION: GP4 0x004e8b00
int32_t __fastcall FUN_004e8b00(Unknown_004e8b00* self, void* /*edx*/) {
    const int32_t count = self->Count00;
    int32_t result = 0;
    if (count > 0) {
        uint8_t* used = self->Used0c;
        int32_t slot = 0;
        while (used[slot] != 0) {
            slot++;
            if (slot >= count) {
                return result;
            }
        }
        result = (int32_t)((uint32_t)self->Stride04 * (uint32_t)slot + (uint32_t)self->Base10);
        used[slot] = 1;
    }
    return result;
}
GP4_IMPL(0x004e8b00, FUN_004e8b00, "thiscall(ptr[0x20]:{0:i32[-1..6], 4:i32, 0xc:ptr[0x20]:u8{0,0,1,1,1}, 0x10:i32}) -> i32")
