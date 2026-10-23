#include <gp4/gp4.h>

typedef void(__fastcall* ElementCtor_00446870)(void* self, void* /*edx*/);

// Runs a thiscall constructor over `count` elements of `stride` bytes starting at `first` (nothing when count <= 0).
// FUNCTION: GP4 0x00446870
void __stdcall FUN_00446870(uint8_t* first, int32_t stride, int32_t count, ElementCtor_00446870 ctor) {
    if ((int32_t)((uint32_t)count - 1u) >= 0) {
        uint8_t* element = first;
        uint32_t remaining = (uint32_t)count;
        do {
            ctor(element, nullptr);
            element += stride;
            remaining--;
        } while (remaining != 0);
    }
}
GP4_IMPL(0x00446870, FUN_00446870, "stdcall(ptr[0x400]:bytes, i32[0..0x28], i32[-2..8], u32{=0x0048ec00,0x005c48f0}) -> void")
