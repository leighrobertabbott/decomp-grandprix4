#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b1b90_Object {
    const uint32_t* Vptr00;
    uint8_t Unknown04[2];
    uint16_t Count06;
};
struct Unknown_005b1b90 {
    uint8_t Unknown00[8];
    Unknown_005b1b90_Object* Object08;
};
#pragma pack(pop)

typedef int32_t(__fastcall* Method_005b1b90)(Unknown_005b1b90_Object*, const uint32_t*, int32_t, int32_t, int32_t);

// Returns 8000 (0x1f40) when the low word of `index` is not below the object's count (+6 of the object
// at +8); otherwise forwards to the object's virtual method at vtable +0x10 with (arg, index, index).
// FUNCTION: GP4 0x005b1b90
int32_t __fastcall FUN_005b1b90(Unknown_005b1b90* self, void* /*edx*/, int32_t index, int32_t arg) {
    Unknown_005b1b90_Object* object = self->Object08;
    if ((uint16_t)index >= object->Count06) {
        return 8000;
    }
    const uint32_t* vtable = object->Vptr00;
    return ((Method_005b1b90)vtable[4])(object, vtable, arg, index, index);
}
GP4_IMPL(0x005b1b90, FUN_005b1b90,
         "thiscall(ptr[0x20]:{8:ptr[0x18]:{0:u32{=0x005f9a10}, 4:u16[0..8], 6:u16[0..8], 8:ptr[0x40]:bytes, 0xc:ptr[0x20]:bytes}}, i32{=0,1,2,3,4,5,6,7,8,9,-1,0x10001,0x20003}, i32) -> i32")
