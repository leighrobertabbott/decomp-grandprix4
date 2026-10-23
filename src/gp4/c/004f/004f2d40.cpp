#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004f2d40 {
    uint8_t Unknown00[0x24];
    uint8_t* Flags24;
    uint8_t* Flags28;
    int32_t* Values2c;
    uint8_t Unknown30[0x24];
    int32_t Count54;
};
#pragma pack(pop)

// Clears the first Count54 entries of the three parallel arrays: the dwords at +0x2c and the bytes at
// +0x24 and +0x28.
// FUNCTION: GP4 0x004f2d40
void __fastcall FUN_004f2d40(Unknown_004f2d40* self, void* /*edx*/) {
    int32_t i = 0;
    if (0 < self->Count54) {
        do {
            self->Values2c[i] = 0;
            self->Flags24[i] = 0;
            self->Flags28[i] = 0;
            i++;
        } while (i < self->Count54);
    }
}
GP4_IMPL(0x004f2d40, FUN_004f2d40, "thiscall(ptr[0x60]:{0x24:ptr[0x40]:bytes, 0x28:ptr[0x40]:bytes, 0x2c:ptr[0x100]:bytes, 0x54:i32[-1..8]}) -> void")
