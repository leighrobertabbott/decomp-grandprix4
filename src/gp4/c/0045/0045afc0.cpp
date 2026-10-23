#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_0045afc0 { uint8_t Unknown00[4]; int32_t Value04; void* Table08; int32_t Index0c; };
#pragma pack(pop)

// Stores its three stack arguments at +4, +8 and +0xc of the object, then runs the slot-reset routine
// 0x0045ad10 on it (`ret 12`).
// FUNCTION: GP4 0x0045afc0
void __fastcall FUN_0045afc0(Unknown_0045afc0* self, void* /*edx*/, int32_t first, void* second, int32_t third) {
    self->Value04 = first;
    self->Table08 = second;
    self->Index0c = third;
    gp4::thiscall_<0x0045ad10, void>(self);
}
GP4_IMPL(0x0045afc0, FUN_0045afc0, "thiscall(ptr[0x20]:bytes, i32, ptr[0x20]:{0:ptr[0x70]:bytes, 4:ptr[0x140]:bytes, 8:ptr[0x300]:bytes, 0xc:ptr[0x40]:bytes, 0x10:ptr[0x60]:bytes, 0x14:ptr[0xa0]:bytes, 0x18:ptr[0x2c0]:bytes}, i32[0..3]) -> void")
