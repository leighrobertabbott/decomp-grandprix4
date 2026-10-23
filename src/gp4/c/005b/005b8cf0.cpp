#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b8cf0 {
    uint8_t Unknown00[0x4c];
    void* Slots4c[0x1001];
    int32_t Next4050;
    uint8_t Unknown4054[0x10];
};
#pragma pack(pop)

// Releases the object in slot `index` (the pointer array starting at +0x4c): runs 0x005b8bc0 on it (frees
// its buffer), frees the object itself with 0x00446a60, clears the slot and lowers the "first free slot"
// hint at +0x4050 to `index` when it was higher. An empty slot does nothing.
// FUNCTION: GP4 0x005b8cf0
void __fastcall FUN_005b8cf0(Unknown_005b8cf0* self, void* /*edx*/, int32_t index) {
    void* slot = self->Slots4c[index];
    if (slot != 0) {
        gp4::thiscall_<0x005b8bc0, void>(slot);
        gp4::cdecl_<0x00446a60, int>(slot);
        self->Slots4c[index] = 0;
        if (self->Next4050 > index) {
            self->Next4050 = index;
        }
    }
}
GP4_IMPL(0x005b8cf0, FUN_005b8cf0, "thiscall(ptr[0x4060]:{0x4c*0x80/4:nptr[0x10]:{0:u32{=0,0x12345678}}, 0x4050:i32[0..40]}, i32[0..31]) -> void")
