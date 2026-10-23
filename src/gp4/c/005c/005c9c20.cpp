#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c9c20_Widget { uint8_t Unknown00[4]; int32_t Kind04; uint8_t Unknown08[0x38]; };
struct Unknown_005c9c20 {
    uint8_t Unknown00[0x3c4];
    int32_t Count3c4;
    int32_t* Ids3c8;
    uint8_t Unknown3cc[0x34];
};
#pragma pack(pop)

// Looks every id of the list at +0x3c8 (+0x3c4 entries) up in the widget table held by the global 0x00b471c4
// (0x005bcd00); each widget of kind 4 is released with 0x005cbb60.
// FUNCTION: GP4 0x005c9c20
void __fastcall FUN_005c9c20(Unknown_005c9c20* self, void* /*edx*/) {
    int32_t i = 0;
    if (self->Count3c4 > 0) {
        do {
            Unknown_005c9c20_Widget* widget = reinterpret_cast<Unknown_005c9c20_Widget*>(
                gp4::thiscall_<0x005bcd00, int32_t>(GP4_GLOBAL(void*, 0x00b471c4), self->Ids3c8[i]));
            if (widget != nullptr && widget->Kind04 == 4) {
                gp4::thiscall_<0x005cbb60, void>(widget);
            }
            i++;
        } while (i < self->Count3c4);
    }
}
GP4_IMPL(0x005c9c20, FUN_005c9c20, "thiscall(ptr[0x400]:{0x3c4:i32[0..4], 0x3c8:ptr[0x40]:i32{=0,1,2,3}}) -> void; gfields={0x00b471c4:ptr[0x100]:{0x14*3/4:nptr[0x40]:{0:u32{=0x005fa5b8}, 4:i32{=4,4,3}, 0x20:i32[-1..4], 0x28:nptr[0x20]:u32{=0,1,2,3,4,5,6,7}}}, 0x00b36b0c*8/4:nptr[0x10]:{0:u32{=0,0x12345678}}, 0x00b3ab10:i32[0..40]}")
