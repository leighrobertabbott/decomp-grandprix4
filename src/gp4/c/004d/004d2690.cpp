#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004d2690 {
    uint8_t Unknown00[0x8c];
    void* Held8c;
};
#pragma pack(pop)

// Asks the object at +0x8c for its entry 7 (0x005ab750); when there is one, re-initialises it as a
// kind-1 event record (0x005ab5e0) whose payload is the low word of the argument as a float. Then
// runs the empty routine 0x005ae990 and returns what the last call left in eax (always 0) (`ret 4`).
// FUNCTION: GP4 0x004d2690
uint32_t __fastcall FUN_004d2690(Unknown_004d2690* self, void* /*edx*/, uint32_t value) {
    void* entry = reinterpret_cast<void*>(gp4::thiscall_<0x005ab750, int32_t>(self->Held8c, 7u));
    uint32_t result = 0;
    if (entry != nullptr) {
        float payload = (float)(int32_t)(value & 0xffff);
        result = gp4::thiscall_<0x005ab5e0, uint32_t>(entry, payload);
    }
    gp4::cdecl_<0x005ae990, void>();
    return result;
}
GP4_IMPL(0x004d2690, FUN_004d2690, "thiscall(ptr[0x98]:{0x8c:ptr[0x20]:{0x14:ptr[0x20]:{0:u32{=0x005f9c4c}, 4:u16, 6:u16[0..8], 8:ptr[0x40]:{0*8/4:nptr[0x100]:bytes}, 0xc:ptr[0x20]:bytes}}}, i32) -> u32")
