#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ae9b0 { const uint32_t* Vptr00; };
#pragma pack(pop)

typedef uint32_t (__fastcall* Unknown_005ae9b0_Method)(Unknown_005ae9b0*, void*, uint32_t);

// FUN_005ac7a0 installs the real vtable at 0x005f9c80. Its +0x78 slot
// is FUN_005b3cd0, which queries a channel through the table at self+0x25c.
// FUNCTION: GP4 0x005ae9b0
uint32_t __fastcall FUN_005ae9b0(Unknown_005ae9b0* self, void* /*edx*/, uint32_t channel) {
    Unknown_005ae9b0_Method method =
        reinterpret_cast<Unknown_005ae9b0_Method>(self->Vptr00[0x78 / 4]);
    return method(self, nullptr, channel);
}
GP4_IMPL(0x005ae9b0, FUN_005ae9b0, "thiscall(ptr[0x2a0]:{*bytes, 0:u32{=0x005f9c80}, 0x25c:ptr[0x40]:{0*16/4:nptr[16]:com=IDirectSoundBuffer}}, u32{=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,0x10003,0xffff0007}) -> u32")
