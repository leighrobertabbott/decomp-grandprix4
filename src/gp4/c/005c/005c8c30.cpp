#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c8c30 { uint8_t Unknown00[0x4c]; uint8_t Flag4c; uint8_t Unknown4d[0xb3]; };
#pragma pack(pop)

// Releases the held DirectInput device through 0x005c8c00, then sets the byte at +0x4c to 1.
// FUNCTION: GP4 0x005c8c30
void __fastcall FUN_005c8c30(Unknown_005c8c30* self, void* /*edx*/) {
    gp4::thiscall_<0x005c8c00, void>(self);
    self->Flag4c = 1;
}
GP4_IMPL(0x005c8c30, FUN_005c8c30, "thiscall(ptr[0x100]:{4:nptr[16]:com=IDirectInputDevice8A}) -> void; gfields={0x00b2e80c:u32{=0,1,1}}")
