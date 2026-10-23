#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_0045e790_Entry { uint32_t Value00; uint32_t Value04; uint8_t Unknown08[0x14]; };
struct Unknown_0045e790 { uint8_t Unknown00[0xc]; Unknown_0045e790_Entry* Entries0c; };
#pragma pack(pop)

// Copies the dwords +0 and +4 of entry `index` (0x1c-byte entries behind the pointer at +0xc) to the two
// output dwords.
// FUNCTION: GP4 0x0045e790
void __fastcall FUN_0045e790(Unknown_0045e790* self, void* /*edx*/, int32_t index, uint32_t* first, uint32_t* second) {
    *first = self->Entries0c[index].Value00;
    *second = self->Entries0c[index].Value04;
}
GP4_IMPL(0x0045e790, FUN_0045e790, "thiscall(ptr[0x20]:{0xc:ptr[0x100]:bytes}, i32[0..8], ptr[4]:bytes, ptr[4]:bytes) -> void")
