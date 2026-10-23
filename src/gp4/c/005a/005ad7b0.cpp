#include <gp4/gp4.h>
#include <gp4/dsound.h>

#pragma pack(push, 1)
struct Unknown_005ad7b0 {
    uint8_t Unknown00[0x4c];
    int32_t Mode4c;
    uint8_t Unknown50[0x210];
    IDirectSound3DBuffer** Buffers3D260;
    uint32_t Apply264;
};
#pragma pack(pop)

// Sets the position of one 3D sound buffer: runs the mode check 0x005a9b40 on the four arguments (its result is
// not used). When the object is in mode 4 it calls IDirectSound3DBuffer::SetPosition(x, y, z, [+0x264]) (vtable
// +0x4c) on the buffer selected by the low 16 bits of `id` in the table at +0x260; returns 0xbbf when the table has
// no buffer for it and 1 when the call returns a nonzero HRESULT. Otherwise returns 0. (The 3D-buffer table at
// +0x260 sits next to the sound-buffer table at +0x25c.)
// FUNCTION: GP4 0x005ad7b0
int32_t __fastcall FUN_005ad7b0(Unknown_005ad7b0* self, void* /*edx*/, uint32_t id, float x, float y, float z) {
    gp4::thiscall_<0x005a9b40, int32_t>(self, id, x, y, z);
    if (self->Mode4c == 4) {
        IDirectSound3DBuffer* buffer = self->Buffers3D260[id & 0xffff];
        if (buffer == nullptr) {
            return 0xbbf;
        }
        HRESULT_ result = buffer->SetPosition(x, y, z, self->Apply264);
        if (result != 0) {
            return 1;
        }
    }
    return 0;
}
GP4_IMPL(0x005ad7b0, FUN_005ad7b0, "thiscall(ptr[0x280]:{0x4c:i32{=0,1,4,4}, 0x14:ptr[0x40]:u32{=0,1}, 0x260:ptr[0x80]:{0*4/4:nptr[16]:com=IDirectSound3DBuffer}, 0x264:u32{=0,1,2}}, u32{=0,1,2,3,0x10000,0x10001}, f32, f32, f32) -> i32")
