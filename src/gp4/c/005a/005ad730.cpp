#include <gp4/gp4.h>
#include <gp4/dsound.h>

#pragma pack(push, 1)
struct Unknown_005ad730 {
    uint8_t Unknown00[0x25c];
    IDirectSoundBuffer8** Buffers25c;
};
#pragma pack(pop)

// Sets the volume of one sound buffer (selected by the low 16 bits of `id` in the pointer table at +0x25c).
// A missing buffer gives 0xbbf. The requested attenuation (low 16 bits of `volume`, capped at 10000) is compared
// with the buffer's current volume read with GetVolume (vtable +0x18, written over the `volume` argument slot);
// when the current volume already equals -attenuation nothing is done and 0 is returned. Otherwise SetVolume
// (vtable +0x3c) is called with -attenuation and the result is 1 when that call returned a nonzero HRESULT, else 0.
// FUNCTION: GP4 0x005ad730
int32_t __fastcall FUN_005ad730(Unknown_005ad730* self, void* /*edx*/, uint32_t id, uint32_t volume) {
    uint32_t attenuation = volume;
    if ((uint16_t)attenuation > 10000) {
        attenuation = 10000;
    }
    const uint32_t index = id & 0xffff;
    IDirectSoundBuffer8* buffer = self->Buffers25c[index];
    if (buffer == nullptr) {
        return 0xbbf;
    }
    buffer->GetVolume(&volume);
    attenuation &= 0xffff;
    const int32_t target = -(int32_t)attenuation;
    if ((int32_t)volume == target) {
        return 0;
    }
    buffer = self->Buffers25c[index];
    return buffer->SetVolume(target) != 0 ? 1 : 0;
}
GP4_IMPL(0x005ad730, FUN_005ad730, "thiscall(ptr[0x270]:{0x25c:ptr[0x10]:{0*4/4:nptr[16]:com=IDirectSoundBuffer}}, u32{=0,1,2,3,0x10001,0xffff0003}, u32{=0,1,100,5000,10000,10001,0x12710,0xffff}) -> i32")
