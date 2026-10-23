#include <gp4/gp4.h>
#include <gp4/dsound.h>

#pragma pack(push, 1)
struct Unknown_005b3b80 {
    uint8_t Unknown00[0x4c];
    uint32_t Mode4c;
    uint8_t Unknown50[0x180];
    IDirectSound3DListener* Listener1d0;
    uint8_t Unknown1d4[0x90];
    uint32_t Apply264;
};
#pragma pack(pop)

// SetVelocity (slot 0x40) of the listener interface at +0x1d0 with raw dwords: x, y, z, apply.
typedef int32_t(__stdcall* ListenerSetVelocity_005b3b80)(IDirectSound3DListener*, uint32_t, uint32_t, uint32_t,
                                                         uint32_t);

// Stores the three stack dwords (a velocity vector) via 0x005a9310 and, when the mode at +0x4c is 4,
// forwards them with the apply flag at +0x264 to the listener interface's SetVelocity (vtable +0x40).
// Returns 1 when that mode has no listener or the call returned a non-zero HRESULT, else 0.
// FUNCTION: GP4 0x005b3b80
int32_t __fastcall FUN_005b3b80(Unknown_005b3b80* self, void* /*edx*/, uint32_t x, uint32_t y, uint32_t z) {
    gp4::thiscall_<0x005a9310, int32_t>(self, x, y, z);
    if (self->Mode4c == 4) {
        IDirectSound3DListener* listener = self->Listener1d0;
        if (listener == nullptr) {
            return 1;
        }
        const uint32_t* vtable = *reinterpret_cast<const uint32_t* const*>(listener);
        const ListenerSetVelocity_005b3b80 method = reinterpret_cast<ListenerSetVelocity_005b3b80>(vtable[0x40 / 4]);
        if (method(listener, x, y, z, self->Apply264) != 0) {
            return 1;
        }
    }
    return 0;
}
GP4_IMPL(0x005b3b80, FUN_005b3b80,
         "thiscall(ptr[0x270]:{0x4c:u32{=0,4}, 0x1d0:nptr[16]:com=IDirectSound3DListener, 0x264:u32}, u32, u32, u32) -> i32")
