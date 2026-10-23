#include <gp4/gp4.h>
#pragma pack(push, 1)
struct Unknown_005ae530_Item { uint8_t Unknown00[0x30]; uint8_t Flag30; uint8_t Flag31; };
struct Unknown_005ae530 { uint32_t* Vtable00; uint8_t Unknown04[0x14]; Unknown_005ae530_Item** Items18; uint8_t Unknown1c[0x1a]; uint16_t Count36; uint8_t Unknown38[4]; uint8_t Flag3c; };
#pragma pack(pop)
typedef void (__fastcall *Unknown_005ae530_Method)(Unknown_005ae530*, void*);
// FUNCTION: GP4 0x005ae530
void __fastcall FUN_005ae530(Unknown_005ae530* self, void*) {
    for (int32_t i=0; i<self->Count36; ++i) {
        if (self->Items18[i]) {
            ((Unknown_005ae530_Method)self->Vtable00[0xc/4])(self, 0);
            if (self->Items18) {
                self->Items18[i]->Flag31 = 0;
                self->Items18[i]->Flag30 = 0;
            }
            ((Unknown_005ae530_Method)self->Vtable00[0x14/4])(self, 0);
        }
    }
}
GP4_IMPL(0x005ae530, FUN_005ae530, "thiscall(ptr[0x2a0]:{*bytes, 0:u32{=0x005f9c80}, 0x18:ptr[0x40]:{0*16/4:nptr[0x38]:bytes}, 0x36:u16[0..8], 0x3c:u8{=0,1,2}}) -> void")
