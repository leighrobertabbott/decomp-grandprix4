#include <gp4/gp4.h>
#include <gp4/dsound.h>

#pragma pack(push, 1)
struct Unknown_005adbd0 {
    uint8_t Unknown00[0x25c];
    IDirectSoundBuffer8** Buffers25c;
};
#pragma pack(pop)

// Queries the sound buffer with the given index (arg & 0xffff, pointer table at +0x25c) through its
// GetStatus (vtable +0x24) and stores in *out whether the status has bit 0 (playing) set. A missing
// buffer stores 0 and returns 1; a failed query returns 1 without storing; otherwise returns 0 (`ret 8`).
// FUNCTION: GP4 0x005adbd0
int32_t __fastcall FUN_005adbd0(Unknown_005adbd0* self, void* /*edx*/, uint32_t index, uint32_t* out) {
    IDirectSoundBuffer8* buffer = self->Buffers25c[index & 0xffff];
    if (buffer == nullptr) {
        *out = 0;
        return 1;
    }
    if (buffer->GetStatus(&index) != 0) {
        return 1;
    }
    if ((index & 1) != 0) {
        *out = 1;
        return 0;
    }
    *out = 0;
    return 0;
}
GP4_IMPL(0x005adbd0, FUN_005adbd0, "thiscall(ptr[0x270]:{0x25c:ptr[0x10]:{0*4/4:nptr[16]:com=IDirectSoundBuffer}}, u32{=0,1,2,3,0x10001,0xffff0003}, ptr[8]:bytes) -> i32")
