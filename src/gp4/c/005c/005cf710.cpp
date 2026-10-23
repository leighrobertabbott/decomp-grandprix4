#include <gp4/gp4.h>
#pragma pack(push, 1)
struct Unknown_005cf710 { uint8_t Unknown00[0x1c]; uint8_t* Text1c; };
#pragma pack(pop)
// FUNCTION: GP4 0x005cf710
void __fastcall FUN_005cf710(Unknown_005cf710* self, void*, const uint8_t* source, int32_t count) {
    self->Text1c = gp4::cdecl_<0x00446a40, uint8_t*>(count);
    for (int32_t i=0; i<count; ++i) self->Text1c[i] = source[i*2];
    self->Text1c[count-1] = 0;
}
GP4_IMPL(0x005cf710, FUN_005cf710, "thiscall(ptr[0x24]:bytes, ptr[0x80]:bytes, i32[0..32]) -> void")
