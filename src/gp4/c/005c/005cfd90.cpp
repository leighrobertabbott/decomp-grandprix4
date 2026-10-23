#include <gp4/gp4.h>

struct Unknown_005cfd90_Object {
    virtual void Slot00() = 0;
    virtual void Slot04() = 0;
    virtual void Slot08() = 0;
};

#pragma pack(push, 1)
struct Unknown_005cfd90 {
    uint8_t Unknown00[0x24];
    uint8_t Object24[0x5e0];
    uint8_t Object604[0x5e0];
    uint8_t Objectbe4[0x5e0];
    uint8_t Object11c4[0x5e0];
    uint8_t Object17a4[0x5e0];
};
#pragma pack(pop)

// Constructor 0x005cf850 creates these five objects using 0x005bd350, which sets vtable 0x005fa138.
// FUNCTION: GP4 0x005cfd90
void __fastcall FUN_005cfd90(Unknown_005cfd90* self, void*) {
    reinterpret_cast<Unknown_005cfd90_Object*>(self->Object17a4)->Slot08();
    reinterpret_cast<Unknown_005cfd90_Object*>(self->Object11c4)->Slot08();
    reinterpret_cast<Unknown_005cfd90_Object*>(self->Objectbe4)->Slot08();
    reinterpret_cast<Unknown_005cfd90_Object*>(self->Object604)->Slot08();
    reinterpret_cast<Unknown_005cfd90_Object*>(self->Object24)->Slot08();
}
GP4_IMPL(0x005cfd90, FUN_005cfd90, "thiscall(ptr[0x1d90]:{0x24*5/0x5e0:u32{=0x005fa138}, 0x15c*5/0x5e0:ptr[0x21490]:{0x21480:f32}, 0x1e0*5/0x5e0:f32}) -> void; gfields={0x00b4764a:u8{=0,1}, 0x00b47650:u32, 0x009ed5cd:u8, 0x00b308e0:nptr[0x18]:{0x10:nptr[0xc]:{0:nptr[0xc]:{0:u32{=0},8:u32[0..255]},8:u32[0..255]}}, 0x00b304d4*256/1:u8}")

