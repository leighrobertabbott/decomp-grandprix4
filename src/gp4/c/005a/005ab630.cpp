#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab630 {
    uint8_t Unknown00[0x10];
    uint32_t Kind10;
    uint32_t Value14;
    uint8_t Unknown18[0xe8];
};
#pragma pack(pop)

// Reads the payload of a kind 1 event record (the one built by 0x005ab5e0): stores the dword at +0x14
// through the out pointer and returns 0. Any other kind returns 4000 (0xfa0) without writing.
// FUNCTION: GP4 0x005ab630
int32_t __fastcall FUN_005ab630(Unknown_005ab630* self, void* /*edx*/, uint32_t* out) {
    if (self->Kind10 != 1) {
        return 4000;
    }
    *out = self->Value14;
    return 0;
}
GP4_IMPL(0x005ab630, FUN_005ab630, "thiscall(ptr[0x100]:{0x10:u32{=0,1,1,2}}, ptr[8]:bytes) -> i32")
