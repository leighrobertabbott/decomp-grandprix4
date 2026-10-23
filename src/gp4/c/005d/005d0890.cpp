#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d0890 {
    uint32_t Value00;
    uint32_t Value04;
    uint32_t Value08;
    uint32_t Value0c;
    uint8_t Unknown10[0xc];
    uint32_t Value1c;
    uint32_t Value20;
    uint32_t Value24;
    uint32_t Value28;
    uint32_t Value2c;
    uint32_t Value30;
    uint32_t Value34;
    uint8_t Unknown38[0x18];
    uint32_t Value50;
    uint8_t Byte54;
    uint8_t Unknown55[3];
    uint32_t Value58;
    uint32_t Value5c;
    uint32_t Value60;
    uint32_t Value64;
    uint32_t Value68;
    uint32_t Value6c;
    uint8_t Byte70;
    uint8_t Unknown71[3];
    uint32_t Value74;
    uint8_t Byte78;
    uint8_t Byte79;
    uint8_t Unknown7a[6];
};
#pragma pack(pop)

// Initialiser: zeroes the fields, with +0x64 = 1 and +0x5c = 100. Returns the object.
// FUNCTION: GP4 0x005d0890
Unknown_005d0890* __fastcall FUN_005d0890(Unknown_005d0890* self) {
    self->Value08 = 0;
    self->Value0c = 0;
    self->Value04 = 0;
    self->Value00 = 0;
    self->Value1c = 0;
    self->Value20 = 0;
    self->Value24 = 0;
    self->Value28 = 0;
    self->Value2c = 0;
    self->Value30 = 0;
    self->Value34 = 0;
    self->Value60 = 0;
    self->Value64 = 1;
    self->Value68 = 0;
    self->Value6c = 0;
    self->Byte70 = 0;
    self->Byte78 = 0;
    self->Value74 = 0;
    self->Value50 = 0;
    self->Byte54 = 0;
    self->Value58 = 0;
    self->Value5c = 100;
    self->Byte79 = 0;
    return self;
}
GP4_IMPL(0x005d0890, FUN_005d0890, "thiscall(ptr[0x88]:bytes) -> i32")
