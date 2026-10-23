#include <gp4/gp4.h>
#include <gp4/dsound.h>

#pragma pack(push, 1)
struct Unknown_005b3be0 {
    uint8_t Unknown00[0x4c];
    uint32_t Mode4c;
    uint8_t Unknown50[0x180];
    IDirectSound3DListener* Listener1d0;
    uint8_t Unknown1d4[0x90];
    uint32_t Apply264;
};
#pragma pack(pop)

// SetOrientation (slot 0x34) of the listener interface at +0x1d0 with raw dwords: front x, y, z, top x, y, z, apply.
typedef int32_t(__stdcall* ListenerSetOrientation_005b3be0)(IDirectSound3DListener*, uint32_t, uint32_t, uint32_t,
                                                            uint32_t, uint32_t, uint32_t, uint32_t);

// Stores the six stack dwords (an orientation: front and top vectors) via 0x005a9370 and, when the mode at +0x4c
// is 4, forwards them with the apply flag at +0x264 to the listener interface's SetOrientation (vtable +0x34).
// Returns 1 when that mode has no listener or the call returned a non-zero HRESULT, else 0.
// FUNCTION: GP4 0x005b3be0
int32_t __fastcall FUN_005b3be0(Unknown_005b3be0* self, void* /*edx*/, uint32_t fx, uint32_t fy, uint32_t fz,
                                uint32_t tx, uint32_t ty, uint32_t tz) {
    gp4::thiscall_<0x005a9370, int32_t>(self, fx, fy, fz, tx, ty, tz);
    if (self->Mode4c == 4) {
        IDirectSound3DListener* listener = self->Listener1d0;
        if (listener == nullptr) {
            return 1;
        }
        const uint32_t* vtable = *reinterpret_cast<const uint32_t* const*>(listener);
        const ListenerSetOrientation_005b3be0 method = reinterpret_cast<ListenerSetOrientation_005b3be0>(vtable[0x34 / 4]);
        if (method(listener, fx, fy, fz, tx, ty, tz, self->Apply264) != 0) {
            return 1;
        }
    }
    return 0;
}
GP4_IMPL(0x005b3be0, FUN_005b3be0,
         "thiscall(ptr[0x270]:{0x4c:u32{=0,4}, 0x1d0:nptr[16]:com=IDirectSound3DListener, 0x264:u32}, u32, u32, u32, u32, u32, u32) -> i32")
