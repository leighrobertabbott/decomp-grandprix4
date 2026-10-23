#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004d8a40 {
    uint8_t Unknown00[0x34];
    int32_t Value34;
    int32_t Count38;
    uint8_t Unknown3c[0x10];
    uint32_t BufferSize4c;
    uint8_t* Buffer50;
    int32_t Field54;
    int32_t* Table58;
    uint8_t Flag5c;
    uint8_t Unknown5d[3];
    uint8_t* Cursor60;
    int32_t Field64;
    int32_t Field68;
};
#pragma pack(pop)

// Resets a bit buffer: stores the two arguments, zeroes count+1 dwords of the table at +0x58, zeroes the
// byte buffer at +0x50 (+0x4c bytes) and rewinds the cursor/counter fields.
// FUNCTION: GP4 0x004d8a40
int32_t __fastcall FUN_004d8a40(Unknown_004d8a40* self, void* /*edx*/, int32_t value, int32_t count) {
    self->Value34 = value;
    self->Count38 = count;
    for (int32_t i = 0; i < count + 1; i++) {
        self->Table58[i] = 0;
        count = self->Count38;
    }
    uint32_t size = self->BufferSize4c;
    self->Field64 = 0;
    self->Field68 = 0;
    uint8_t* buffer = self->Buffer50;
    for (uint32_t n = size >> 2; n != 0; n--) {
        *(uint32_t*)buffer = 0;
        buffer += 4;
    }
    for (uint32_t n = size & 3; n != 0; n--) {
        *buffer++ = 0;
    }
    self->Field54 = self->Count38;
    self->Flag5c = 0;
    self->Cursor60 = self->Buffer50;
    return 0;
}
GP4_IMPL(0x004d8a40, FUN_004d8a40,
         "thiscall(ptr[0x80]:{0x4c:u32[0..0x40], 0x50:ptr[0x48]:bytes, 0x58:ptr[0x60]:bytes}, i32, i32[-3..16]) -> i32")
