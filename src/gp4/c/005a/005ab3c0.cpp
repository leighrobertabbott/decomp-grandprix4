#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab3c0_Owner {
    uint8_t Unknown00[0x20];
    const int32_t* Table20;
};
struct Unknown_005ab3c0 {
    uint8_t Unknown00[0x1c];
    Unknown_005ab3c0_Owner* Owner1c;
    uint8_t Unknown20[0x1b];
    uint8_t Active3b;
    uint8_t Unknown3c[0x18];
    int16_t Index54;
};
#pragma pack(pop)

// Looks up the entry selected by the signed word +0x54 in the table at owner(+0x1c)->+0x20; returns 0
// when the index is -1, the byte +0x3b is not 1 or there is no owner.
// FUNCTION: GP4 0x005ab3c0
int32_t __fastcall FUN_005ab3c0(Unknown_005ab3c0* self, void* /*edx*/) {
    int16_t index = self->Index54;
    if (index != -1 && self->Active3b == 1 && self->Owner1c != 0) {
        return self->Owner1c->Table20[index];
    }
    return 0;
}
GP4_IMPL(0x005ab3c0, FUN_005ab3c0,
         "thiscall(ptr[0x60]:{0x54:i16{=-1,0,1,2,3,15}, 0x3b:u8{=0,1}, 0x1c:nptr[0x30]:{0x20:ptr[0x48]:bytes}}) -> i32")
