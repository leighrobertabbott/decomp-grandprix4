#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b3cd0 {
    const uint32_t* Vptr00;
};
#pragma pack(pop)

typedef uint32_t(__fastcall* Slot130_005b3cd0)(Unknown_005b3cd0*, void*, uint32_t, uint32_t*);

// Slot 0x78 of the vtable 0x005f9c80 (see 0x005b41c0). Asks virtual method 0x130 (vtable +0x130) of the
// object with (id, &id); if it returns nonzero that value with its low byte cleared is returned, otherwise
// 1 when the id (which the method may have rewritten through the pointer) equals 1, else 0.
// FUNCTION: GP4 0x005b3cd0
uint32_t __fastcall FUN_005b3cd0(Unknown_005b3cd0* self, void* /*edx*/, uint32_t id) {
    uint32_t result = ((Slot130_005b3cd0)self->Vptr00[0x130 / 4])(self, 0, id, &id);
    if (result != 0) {
        return result & 0xffffff00u;
    }
    return id == 1;
}
GP4_IMPL(0x005b3cd0, FUN_005b3cd0,
         "thiscall(ptr[0x2a0]:{*bytes, 0:u32{=0x005f9c80}, 0x25c:ptr[0x40]:{0*16/4:nptr[16]:com=IDirectSoundBuffer}}, u32{=0,1,2,3,4,0x10002,0xffff0007}) -> u32")
