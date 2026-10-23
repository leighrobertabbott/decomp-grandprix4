#include <gp4/gp4.h>

struct Unknown_005ae8e0;

typedef int32_t (__fastcall *Unknown_005ae8e0_Slot80)(Unknown_005ae8e0* self, void* edx, int32_t index);

#pragma pack(push, 1)
struct Unknown_005ae8e0 {
    uint32_t* Vtable00;
    uint8_t   Unknown04[0x32];
    uint16_t  Count36;
    uint8_t   Unknown38[0x18];
    int32_t*  Table50;
};
#pragma pack(pop)

// Releases entry `index` (the low 16 bits of the argument, signed) of the object: rejects a negative
// index or one above Count36 (returns 1), clears the entry in the table at +0x14 (0x005a9d50), calls
// virtual slot 0x80 with the argument (its result is returned) and zeroes the dword at +0x20 + index*4.
// FUNCTION: GP4 0x005ae8e0
int32_t __fastcall FUN_005ae8e0(Unknown_005ae8e0* self, void* /*edx*/, int32_t arg) {
    int16_t index = (int16_t)arg;
    if (index < 0) {
        return 1;
    }
    if ((int32_t)index > (int32_t)self->Count36) {
        return 1;
    }
    gp4::thiscall_<0x005a9d50, int32_t>(self, arg);
    Unknown_005ae8e0_Slot80 method = (Unknown_005ae8e0_Slot80)self->Vtable00[0x80 / 4];
    int32_t result = method(self, 0, arg);
    int32_t* table = (int32_t*)((uint8_t*)self + 0x20);
    table = *(int32_t**)table;
    table[index] = 0;
    return result;
}
GP4_IMPL(0x005ae8e0, FUN_005ae8e0, "thiscall(ptr[0x90]:{0:ptr[0x90]:{0x80:u32{=0x005cb0b0}}, 0x14:ptr[0x40]:bytes, 0x18:i32{=0,1,2,3,4,5,0x10001,-1}, 0x20:ptr[0x40]:bytes, 0x36:u16[0..8]}, u32{=0,1,2,3,4,5,8,9,10,0x10001,0x10003,0x8000,0xffff,0xffff0003}) -> i32")
