#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a85a0 {
    uint8_t Unknown00[0x3c];
    uint8_t Busy3c;
};
#pragma pack(pop)

// One-shot latch: if the byte at +0x3c is already 1 it spins through a 3001-iteration delay loop
// and returns 5; otherwise it sets the byte to 1 and returns 0.
// FUNCTION: GP4 0x005a85a0
int32_t __fastcall FUN_005a85a0(Unknown_005a85a0* self, void* /*edx*/) {
    if (self->Busy3c == 1) {
        int32_t i = 0;
        do {
            i = i + 1;
        } while (i < 0xbb9);
        return 5;
    }
    self->Busy3c = 1;
    return 0;
}
GP4_IMPL(0x005a85a0, FUN_005a85a0, "thiscall(ptr[0x44]:{0x3c:u8{=0,1,2}}) -> i32")
