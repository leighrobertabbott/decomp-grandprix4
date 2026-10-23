#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a7cf0 {
    uint8_t   Unknown00[6];
    uint16_t  Capacity06;
    uint32_t* Slots08;
};
#pragma pack(pop)

// Counts the nonzero dwords among the first Capacity06 slots of the table at +8.
// FUNCTION: GP4 0x005a7cf0
int32_t __fastcall FUN_005a7cf0(Unknown_005a7cf0* self, void* /*edx*/) {
    int32_t used = 0;
    uint16_t capacity = self->Capacity06;
    if (capacity != 0) {
        const uint32_t* slot = self->Slots08;
        uint32_t remaining = capacity;
        do {
            if (*slot != 0) {
                used++;
            }
            slot++;
            remaining--;
        } while (remaining != 0);
    }
    return used;
}
GP4_IMPL(0x005a7cf0, FUN_005a7cf0, "thiscall(ptr[0x20]:{6:u16[0..8], 8:ptr[0x40]:u32{0,1,2,0xffffffff}}) -> i32")
