#include <gp4/gp4.h>

struct Unknown_005adb30_Buffer;

// Slots 0x40 / 0x44 of the 3D sound buffer (IDirectSound3DBuffer::SetMaxDistance / SetMinDistance):
// stdcall, the object first, then the distance (a float passed as its raw dword) and the apply mode.
typedef int32_t(__stdcall* Unknown_005adb30_Slot)(Unknown_005adb30_Buffer* self, uint32_t distance, uint32_t apply);

#pragma pack(push, 1)
struct Unknown_005adb30_Buffer { uint32_t* Vtable00; };
struct Unknown_005adb30 {
    uint8_t Unknown00[0x260];
    Unknown_005adb30_Buffer** Buffers260;
    uint32_t Apply264;
    uint8_t Unknown268[0x98];
};
#pragma pack(pop)

// Looks up the 3D buffer of the channel given by the low 16 bits of the id in the table at +0x260 and
// sets its maximum distance (slot 0x40, 3rd argument) and then its minimum distance (slot 0x44, 2nd
// argument), both with the apply mode stored at +0x264. Returns 0xbbf when the channel has no buffer,
// 1 when the maximum-distance call returned non-zero, else whether the minimum-distance call did.
// FUNCTION: GP4 0x005adb30
uint32_t __fastcall FUN_005adb30(Unknown_005adb30* self, void* /*edx*/, uint32_t id, uint32_t minDistance, uint32_t maxDistance) {
    uint32_t channel = id & 0xffff;
    Unknown_005adb30_Buffer* buffer = self->Buffers260[channel];
    if (buffer == 0) {
        return 0xbbf;
    }
    Unknown_005adb30_Slot setMax = (Unknown_005adb30_Slot)buffer->Vtable00[0x40 / 4];
    if (setMax(buffer, maxDistance, self->Apply264) != 0) {
        return 1;
    }
    buffer = self->Buffers260[channel];
    Unknown_005adb30_Slot setMin = (Unknown_005adb30_Slot)buffer->Vtable00[0x44 / 4];
    return setMin(buffer, minDistance, self->Apply264) != 0;
}
GP4_IMPL(0x005adb30, FUN_005adb30, "thiscall(ptr[0x270]:{0x260:ptr[0x80]:{0*32/4:nptr[16]:com=IDirectSound3DBuffer}, 0x264:u32{=0,1,2}}, u32{=0,1,2,3,0x10005}, f32, f32) -> u32")
