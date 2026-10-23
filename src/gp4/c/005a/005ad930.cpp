#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ad930 {
    uint32_t* Vtable00;
    uint8_t Unknown04[0x14];
    uint8_t** Items18;
    uint8_t Unknown1c[0x240];
    int32_t* Table25c;
    uint8_t Unknown260[0x20];
};
#pragma pack(pop)

typedef void(__fastcall* Slot)(Unknown_005ad930* self, void* /*edx*/);

// Looks up the channel selected by the low 16 bits of `id`: 0xbbf when the table at +0x25c has no entry
// for it, 1 when the item table at +0x18 has none. Otherwise calls virtual slot 0xc, passes `value` to
// the item (FUN_005b1e30), calls virtual slot 0x14 and returns 0.
// FUNCTION: GP4 0x005ad930
int32_t __fastcall FUN_005ad930(Unknown_005ad930* self, void* /*edx*/, uint32_t id, int32_t value) {
    uint32_t index = id & 0xffff;
    if (self->Table25c[index] == 0) {
        return 0xbbf;
    }
    if (self->Items18[index] == nullptr) {
        return 1;
    }
    ((Slot)self->Vtable00[0xc / 4])(self, nullptr);
    gp4::thiscall_<0x005b1e30, int32_t>(self->Items18[index], value);
    ((Slot)self->Vtable00[0x14 / 4])(self, nullptr);
    return 0;
}
GP4_IMPL(0x005ad930, FUN_005ad930, "thiscall(ptr[0x280]:{0:ptr[0x100]:{0xc:u32{=0x005a85e0}, 0x14:u32{=0x005a85d0}}, 0x18:ptr[0x40]:{0*4/4:nptr[0x100]:bytes}, 0x25c:ptr[0x40]:{0*4/4:u32{=0,1,2}}}, u32{=0,1,2,3,0x10000,0x10001,0x20003}, i32) -> i32")
