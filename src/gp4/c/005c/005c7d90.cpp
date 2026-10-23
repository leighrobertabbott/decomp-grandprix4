#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c7d90 {
    uint8_t Unknown00[8];
    uint8_t Member08[0x34];
    uint8_t Member3c[0x14];
    uint8_t Member50[0x30];
};
#pragma pack(pop)

// Destructor body (the original wraps it in a compiler exception frame): runs 0x005c8c00 on the object
// (releases the DirectInput device held at +4), the empty destructor routine 0x005ae990 on the members
// at +0x50 and +0x3c, and 0x005c7940 on the member at +8 (releases its array and zeroes it).
// FUNCTION: GP4 0x005c7d90
void __fastcall FUN_005c7d90(Unknown_005c7d90* self, void* /*edx*/) {
    gp4::thiscall_<0x005c8c00, void>(self);
    gp4::thiscall_<0x005ae990, void>(self->Member50);
    gp4::thiscall_<0x005ae990, void>(self->Member3c);
    gp4::thiscall_<0x005c7940, void>(self->Member08);
}
GP4_IMPL(0x005c7d90, FUN_005c7d90, "thiscall(ptr[0x80]:{4:nptr[16]:com=IDirectInputDevice8A, 0xc:nptr[0x84]+4:{0:u32[0..3]}}) -> void; gfields={0x00b2e80c:u32{=0,1,1}}")
