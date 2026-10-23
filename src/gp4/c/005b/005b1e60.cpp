#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b1e60 {
    uint8_t Unknown00[6];
    uint16_t Word06;
    uint32_t Value08;
    uint8_t Unknown0c[0x1c];
    uint8_t Flag28;
    uint8_t Flag29;
    uint16_t Word2a;
    uint32_t Value2c;
    uint8_t Flag30;
    uint8_t Flag31;
    uint16_t Word32;
    uint32_t Value34;
};
#pragma pack(pop)

// FUNCTION: GP4 0x005b1e60
void __fastcall FUN_005b1e60(Unknown_005b1e60* self, void*) {
    if (self->Flag29 == 1) {
        self->Value34 = self->Value2c;
        self->Value2c = self->Value08;
        if (self->Flag31 == 0) {
            self->Value34 = self->Value08;
            self->Flag31 = 1;
        }
        self->Flag29 = 0;
    }
    if (self->Flag28 == 1) {
        self->Word32 = self->Word2a;
        self->Word2a = self->Word06;
        if (self->Flag30 == 0) {
            self->Word32 = self->Word06;
            self->Flag30 = 1;
        }
        self->Flag28 = 0;
    }
}
GP4_IMPL(0x005b1e60, FUN_005b1e60, "thiscall(ptr[0x40]:{*bytes, 0x28:u8{0,1,2}, 0x29:u8{0,1,2}, 0x30:u8{0,1,2}, 0x31:u8{0,1,2}}) -> void")
