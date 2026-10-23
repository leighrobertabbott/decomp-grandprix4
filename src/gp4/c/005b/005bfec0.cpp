#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bfec0 {
    uint8_t Unknown00[0x14c];
    const int32_t* Key14c;
    uint8_t Unknown150[0x47c];
    Unknown_005bfec0* Parent5cc;
};
#pragma pack(pop)

// Forwards `mode` and the key pointer at +0x14c to FUN_005bfd80, running it on the parent object at
// +0x5cc when there is one and on this object otherwise.
// FUNCTION: GP4 0x005bfec0
void __fastcall FUN_005bfec0(Unknown_005bfec0* self, void* /*edx*/, int32_t mode) {
    if (self->Parent5cc != nullptr) {
        gp4::thiscall_<0x005bfd80, void>(self->Parent5cc, mode, self->Key14c);
        return;
    }
    gp4::thiscall_<0x005bfd80, void>(self, mode, self->Key14c);
}
GP4_IMPL(0x005bfec0, FUN_005bfec0,
         "thiscall(ptr[0x600]:{0x14c:nptr[8]:{0:i32{=0,1,2,3}}, 0x5cc:nptr[0x600]:{0x5cc:nptr[0x600]:{0x174:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32, 0x18:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32}}}, 0x174:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32, 0x18:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32}}}, 0x174:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32, 0x18:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32, 0x18:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32}}}}, i32{=0,1}) -> void; globals=fuzz:i32")
