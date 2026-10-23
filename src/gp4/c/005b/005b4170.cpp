#include <gp4/gp4.h>
#include <gp4/dsound.h>
#pragma pack(push, 1)
struct Unknown_005b4170 { uint32_t* Vtable00; uint8_t Unknown04[0x258]; IDirectSoundBuffer** Channels25c; };
#pragma pack(pop)
typedef uint8_t (__fastcall *Unknown_005b4170_Query)(Unknown_005b4170*, void*, uint32_t);
// FUNCTION: GP4 0x005b4170
int32_t __fastcall FUN_005b4170(Unknown_005b4170* self, void*, uint32_t index, uint32_t flags) {
    if (((Unknown_005b4170_Query)self->Vtable00[0x78/4])(self, 0, index) == 0) {
        IDirectSoundBuffer* buffer = self->Channels25c[index & 0xffff];
        if (buffer) {
            buffer->Play(0, 0, flags & 0xff);
            return 0;
        }
    }
    return 1;
}
GP4_IMPL(0x005b4170, FUN_005b4170, "thiscall(ptr[0x2a0]:{*bytes, 0:u32{=0x005f9c80}, 0x25c:ptr[0x40]:{0*16/4:nptr[16]:com=IDirectSoundBuffer}}, u32{=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,0x10003,0xffff0007}, u32) -> i32")
