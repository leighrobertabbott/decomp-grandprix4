#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004d24e0 {
    uint8_t Unknown00[0x8c];
    void* Held8c;
};
#pragma pack(pop)

// Asks the object at +0x8c for its entry 0 (0x005ab750); when there is one, tail-jumps into 0x005ab5c0 on
// that entry with the argument and returns its result, otherwise returns 0 (`ret 4`).
// FUNCTION: GP4 0x004d24e0
uint32_t __fastcall FUN_004d24e0(Unknown_004d24e0* self, void* /*edx*/, uint32_t value) {
    void* entry = reinterpret_cast<void*>(gp4::thiscall_<0x005ab750, int32_t>(self->Held8c, 0u));
    if (entry == nullptr) {
        return 0;
    }
    return gp4::thiscall_<0x005ab5c0, uint32_t>(entry, value);
}
GP4_IMPL(0x004d24e0, FUN_004d24e0, "thiscall(ptr[0x98]:{0x8c:ptr[0x20]:{0x14:ptr[0x20]:{0:u32{=0x005f9c4c}, 4:u16, 6:u16[0..8], 8:ptr[0x40]:{0*8/4:nptr[0x100]:bytes}, 0xc:ptr[0x20]:bytes}}}, i32) -> u32")
