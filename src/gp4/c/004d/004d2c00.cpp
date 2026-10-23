#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004d2c00 {
    uint8_t Unknown00[0x9c];
    void* Held9c;
    void* HeldA0;
};
#pragma pack(pop)

// Runs the empty routine 0x005ae990, then for each of the two objects at +0x9c and +0xa0 asks for its entry 0
// (0x005ab750) and, when there is one, re-initialises it as a kind-0 event record with the argument
// (0x005ab5c0). Returns what the last call left in eax (always 0) (`ret 4`).
// FUNCTION: GP4 0x004d2c00
uint32_t __fastcall FUN_004d2c00(Unknown_004d2c00* self, void* /*edx*/, int32_t value) {
    gp4::cdecl_<0x005ae990, void>();
    void* entry = reinterpret_cast<void*>(gp4::thiscall_<0x005ab750, int32_t>(self->Held9c, 0u));
    if (entry != nullptr) {
        gp4::thiscall_<0x005ab5c0, uint32_t>(entry, value);
    }
    entry = reinterpret_cast<void*>(gp4::thiscall_<0x005ab750, int32_t>(self->HeldA0, 0u));
    uint32_t result = 0;
    if (entry != nullptr) {
        result = gp4::thiscall_<0x005ab5c0, uint32_t>(entry, value);
    }
    return result;
}
GP4_IMPL(0x004d2c00, FUN_004d2c00, "thiscall(ptr[0xa8]:{0x9c:ptr[0x20]:{0x14:ptr[0x20]:{0:u32{=0x005f9c4c}, 4:u16, 6:u16[0..8], 8:ptr[0x40]:{0*8/4:nptr[0x100]:bytes}, 0xc:ptr[0x20]:bytes}}, 0xa0:ptr[0x20]:{0x14:ptr[0x20]:{0:u32{=0x005f9c4c}, 4:u16, 6:u16[0..8], 8:ptr[0x40]:{0*8/4:nptr[0x100]:bytes}, 0xc:ptr[0x20]:bytes}}}, i32) -> u32")
