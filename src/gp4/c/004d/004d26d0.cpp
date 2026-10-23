#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004d26d0 {
    uint8_t Unknown00[0x8c];
    void* Held8c;
};
#pragma pack(pop)

// Looks up the entry 7 * id + 8 of the object held at +0x8c (0x005ab750); when there is one, initialises it as a
// float event record (0x005ab5e0) from the sign-extended low word of the second argument. `ret 8`.
// FUNCTION: GP4 0x004d26d0
void __fastcall FUN_004d26d0(Unknown_004d26d0* self, void* /*edx*/, uint32_t id, int32_t value) {
    void* entry = reinterpret_cast<void*>(gp4::thiscall_<0x005ab750, int32_t>(self->Held8c, static_cast<uint32_t>(static_cast<uint8_t>(id)) * 7 + 8));
    if (entry != nullptr) {
        gp4::thiscall_<0x005ab5e0, uint32_t>(entry, static_cast<float>(static_cast<int32_t>(static_cast<int16_t>(value))));
    }
}
GP4_IMPL(0x004d26d0, FUN_004d26d0, "thiscall(ptr[0x98]:{0x8c:ptr[0x20]:{0x14:ptr[0x20]:{0:u32{=0x005f9c4c}, 6:u16[0..36], 8:ptr[0x100]:{0*40/4:nptr[0x100]:bytes}, 0xc:ptr[0x100]:bytes}}}, i32{=0,1,2,3,4,0x105,0x1ff}, i32) -> void")
