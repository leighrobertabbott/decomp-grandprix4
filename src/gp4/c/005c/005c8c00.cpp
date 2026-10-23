#include <gp4/gp4.h>
#include <gp4/dinput8.h>

#pragma pack(push, 1)
struct Unknown_005c8c00 { uint8_t Unknown00[4]; IDirectInputDevice8A* Device04; uint8_t Unknown08[0xf8]; };
#pragma pack(pop)

// When the global flag 0x00b2e80c is nonzero and a DirectInput device is held at +4: unacquires it (vtable +0x20),
// releases it (vtable +8) and clears the pointer.
// FUNCTION: GP4 0x005c8c00
void __fastcall FUN_005c8c00(Unknown_005c8c00* self, void* /*edx*/) {
    if (GP4_GLOBAL(int32_t, 0x00b2e80c) != 0 && self->Device04 != nullptr) {
        self->Device04->Unacquire();
        self->Device04->Release();
        self->Device04 = nullptr;
    }
}
GP4_IMPL(0x005c8c00, FUN_005c8c00, "thiscall(ptr[0x100]:{4:nptr[16]:com=IDirectInputDevice8A}) -> void; gfields={0x00b2e80c:u32{=0,1,1}}")
