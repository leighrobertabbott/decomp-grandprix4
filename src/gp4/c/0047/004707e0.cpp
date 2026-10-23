#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004707e0 {
    uint8_t Unknown000[0xa95];
    uint8_t Flag0Bit0a95;
    uint8_t Unknowna96;
    uint8_t Flag2Bit2a97;
    uint8_t Unknowna98;
    uint8_t Flag4Bit4a99;
    uint8_t Unknowna9a;
    uint8_t Flag1Bit1a9b;
    uint8_t Unknowna9c;
    uint8_t Flag3Bit3a9d;
    uint8_t Unknowna9e;
    uint8_t Flag5Bit5a9f;
    uint8_t Unknownaa0[0xc70 - 0xaa0];
    uint32_t Mask0c70;
};
#pragma pack(pop)

// Stores a six-bit mask at +0xc70 and rebuilds six one-byte flags from it (bit 0 -> +0xa95, bit 1 -> +0xa9b,
// bit 2 -> +0xa97, bit 3 -> +0xa9d, bit 4 -> +0xa99, bit 5 -> +0xa9f). A mask of -1 leaves them all cleared. `ret 4`.
// FUNCTION: GP4 0x004707e0
void __fastcall FUN_004707e0(Unknown_004707e0* self, void* /*edx*/, uint32_t mask) {
    self->Mask0c70 = mask;
    self->Flag0Bit0a95 = 0;
    self->Flag2Bit2a97 = 0;
    self->Flag4Bit4a99 = 0;
    self->Flag1Bit1a9b = 0;
    self->Flag3Bit3a9d = 0;
    self->Flag5Bit5a9f = 0;
    if (mask != 0xffffffffu) {
        if ((mask & 1u) != 0) {
            self->Flag0Bit0a95 = 1;
        }
        if ((mask & 2u) != 0) {
            self->Flag1Bit1a9b = 1;
        }
        if ((mask & 4u) != 0) {
            self->Flag2Bit2a97 = 1;
        }
        if ((mask & 8u) != 0) {
            self->Flag3Bit3a9d = 1;
        }
        if ((mask & 0x10u) != 0) {
            self->Flag4Bit4a99 = 1;
        }
        if ((mask & 0x20u) != 0) {
            self->Flag5Bit5a9f = 1;
        }
    }
}
GP4_IMPL(0x004707e0, FUN_004707e0, "thiscall(ptr[0xc80]:bytes, u32{0xffffffff,0,1,2,4,8,0x10,0x20,0x3f,0x15,0x2a}) -> void")
