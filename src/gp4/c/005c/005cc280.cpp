#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cc280 {
    uint32_t Words00[0x7fff];
    uint16_t Word1fffc;
    uint8_t Unknown1fffe[2];
    uint32_t Block20000[0x500];
    uint8_t Unknown21400[0x80];
    uint32_t Value21480;
    uint32_t Value21484;
    uint32_t Value21488;
    uint32_t Value2148c;
    uint8_t Unknown21490[0x80];
    uint32_t Value21510;
    uint32_t Value21514;
    uint32_t Value21518;
};
#pragma pack(pop)

// Resets the object: sets the flag at +0x21510 to 1, clears the 0x500 dwords at +0x20000 and the
// first 0x1fffe bytes, then zeroes the counters at +0x21480..+0x21488, +0x2148c, +0x21514 and
// +0x21518. Returns the object.
// FUNCTION: GP4 0x005cc280
Unknown_005cc280* __fastcall FUN_005cc280(Unknown_005cc280* self) {
    self->Value21510 = 1;
    for (int i = 0; i < 0x500; i++) {
        self->Block20000[i] = 0;
    }
    for (int i = 0; i < 0x7fff; i++) {
        self->Words00[i] = 0;
    }
    self->Word1fffc = 0;
    self->Value21480 = 0;
    self->Value21484 = 0;
    self->Value21488 = 0;
    self->Value21514 = 0;
    self->Value21518 = 0;
    self->Value2148c = 0;
    return self;
}
GP4_IMPL(0x005cc280, FUN_005cc280, "thiscall(ptr[0x21530]:bytes) -> i32")
