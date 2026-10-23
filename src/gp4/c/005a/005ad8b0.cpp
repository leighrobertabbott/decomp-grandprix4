#include <gp4/gp4.h>
#include <gp4/dsound.h>

#pragma pack(push, 1)
struct Unknown_005ad8b0 {
    uint8_t Unknown00[0x25c];
    IDirectSoundBuffer8** Buffers25c;
};
#pragma pack(pop)

// Sets the playback frequency of one sound buffer (selected by the low 16 bits of `id` in the pointer table at
// +0x25c). A missing buffer gives 0xbbf. The buffer's current frequency is read with GetFrequency (vtable +0x20,
// written over the `id` argument slot); when it already equals `frequency` nothing is done and 0 is returned.
// Otherwise the frequency is clamped to 100..100000 and applied with SetFrequency (vtable +0x44); the result is 1
// when that call returned a nonzero HRESULT and 0 otherwise.
// FUNCTION: GP4 0x005ad8b0
int32_t __fastcall FUN_005ad8b0(Unknown_005ad8b0* self, void* /*edx*/, uint32_t id, uint32_t frequency) {
    const uint32_t index = id & 0xffff;
    IDirectSoundBuffer8* buffer = self->Buffers25c[index];
    if (buffer == nullptr) {
        return 0xbbf;
    }
    buffer->GetFrequency(&id);
    if (id == frequency) {
        return 0;
    }
    if (frequency < 100) {
        frequency = 100;
    } else if (frequency > 100000) {
        frequency = 100000;
    }
    buffer = self->Buffers25c[index];
    return buffer->SetFrequency(frequency) != 0 ? 1 : 0;
}
GP4_IMPL(0x005ad8b0, FUN_005ad8b0, "thiscall(ptr[0x270]:{0x25c:ptr[0x10]:{0*4/4:nptr[16]:com=IDirectSoundBuffer}}, u32{=0,1,2,3,0x10001,0xffff0003}, u32{=0,50,99,100,5000,22050,44100,100000,100001,200000}) -> i32")
