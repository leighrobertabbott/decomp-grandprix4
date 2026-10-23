#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_00477980 { void* Slots[0x10]; };
#pragma pack(pop)

// Calls FUN_00472d60 on the object in slot `index` of this pointer table, passing `first` and the float bits `second`.
// FUNCTION: GP4 0x00477980
void __fastcall FUN_00477980(Unknown_00477980* self, void* /*edx*/, int32_t index, int32_t first, int32_t second) {
    gp4::thiscall_<0x00472d60, void>(self->Slots[index], first, second);
}
GP4_IMPL(0x00477980, FUN_00477980, "thiscall(ptr[0x20]:{0*3/4:ptr[0x40]:bytes}, i32[0..2], i32, u32{=0,0x80000000,0x3f800000,0xbf800000}) -> void")
