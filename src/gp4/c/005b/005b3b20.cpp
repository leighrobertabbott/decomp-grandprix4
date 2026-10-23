#include <gp4/gp4.h>

struct Object_005b3b20;
typedef int32_t(__stdcall* Method38)(Object_005b3b20* self, int32_t first, int32_t second, int32_t third, int32_t last);

#pragma pack(push, 1)
struct Object_005b3b20 { const uint32_t* Vptr00; };
struct Unknown_005b3b20 {
    uint8_t Unknown00[0x4c];
    int32_t State4c;
    uint8_t Unknown50[0x180];
    Object_005b3b20* Target1d0;
    uint8_t Unknown1d4[0x90];
    int32_t Value264;
    uint8_t Unknown268[0x18];
};
#pragma pack(pop)

// Stores the three arguments (0x005a92b0); in state 4 forwards them with the dword at +0x264 to the stdcall virtual
// method at vtable +0x38 of the object at +0x1d0. Returns 1 when that object is missing or its method returned
// nonzero, else 0 (`ret 12`).
// Emulation fill: slot 0x38 with the object and four more dwords has the shape of IDirectSound3DBuffer::SetConeOrientation
// (x, y, z, apply); the real class of the object at +0x1d0 is not confirmed.
// FUNCTION: GP4 0x005b3b20
int32_t __fastcall FUN_005b3b20(Unknown_005b3b20* self, void* /*edx*/, int32_t a, int32_t b, int32_t c) {
    gp4::thiscall_<0x005a92b0, int32_t>(self, a, b, c);
    if (self->State4c == 4) {
        Object_005b3b20* target = self->Target1d0;
        if (target == nullptr) {
            return 1;
        }
        if (reinterpret_cast<Method38>(target->Vptr00[0x38 / 4])(target, a, b, c, self->Value264) != 0) {
            return 1;
        }
    }
    return 0;
}
GP4_IMPL(0x005b3b20, FUN_005b3b20, "thiscall(ptr[0x280]:{0x4c:i32{=4,4,5}, 0x1d0:nptr[16]:com=IDirectSound3DBuffer, 0x264:i32}, i32, i32, i32) -> i32")
