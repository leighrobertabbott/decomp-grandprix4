#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d3fc0_Pair { uint32_t Current; uint32_t Saved; };
struct Unknown_005d3fc0 { uint8_t Unknown00[0x7d0]; Unknown_005d3fc0_Pair Pairs7d0[9]; };
#pragma pack(pop)

// Saves nine current values: copies the dword at +0x7d0 + 8*i to +0x7d4 + 8*i for i = 0..8, then tail-calls
// 0x005cecc0 (which copies the eight dwords at +0x54 to +0x74).
// FUNCTION: GP4 0x005d3fc0
void __fastcall FUN_005d3fc0(Unknown_005d3fc0* self, void* /*edx*/) {
    for (int i = 0; i < 9; i++) {
        self->Pairs7d0[i].Saved = self->Pairs7d0[i].Current;
    }
    gp4::thiscall_<0x005cecc0, void>(self);
}
GP4_IMPL(0x005d3fc0, FUN_005d3fc0, "thiscall(ptr[0x820]:bytes) -> void")
