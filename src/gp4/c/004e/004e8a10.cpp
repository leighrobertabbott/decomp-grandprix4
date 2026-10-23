#include <gp4/gp4.h>

typedef void*(__stdcall* GetProcessHeap_t)();
typedef void*(__stdcall* HeapAlloc_t)(void* heap, uint32_t flags, uint32_t bytes);

#pragma pack(push, 1)
struct Unknown_004e8a10 {
    uint32_t Width00;
    uint32_t Height04;
    uint32_t Size08;
    uint8_t* Row0c;
    uint8_t* Data10;
};
#pragma pack(pop)

// Sets up a width x height byte buffer: stores the width, the height and their product (+0, +4, +8), allocates
// a zeroed `width`-byte block from the process heap into +0xc and a zeroed `width * height`-byte block into
// +0x10. Returns 0. `ret 8`.
// FUNCTION: GP4 0x004e8a10
int32_t __fastcall FUN_004e8a10(Unknown_004e8a10* self, void* /*edx*/, uint32_t width, uint32_t height) {
    self->Row0c = nullptr;
    self->Data10 = nullptr;
    self->Width00 = width;
    self->Height04 = height;
    self->Size08 = width * height;
    self->Row0c = static_cast<uint8_t*>(GP4_IAT(HeapAlloc_t, 0x005f02a8)(GP4_IAT(GetProcessHeap_t, 0x005f02a4)(), 0, width));
    uint8_t* block = static_cast<uint8_t*>(GP4_IAT(HeapAlloc_t, 0x005f02a8)(GP4_IAT(GetProcessHeap_t, 0x005f02a4)(), 0, self->Size08));
    self->Data10 = block;
    for (uint32_t words = self->Size08 >> 2; words != 0; words--) {
        *reinterpret_cast<uint32_t*>(block) = 0;
        block += 4;
    }
    for (uint32_t rest = self->Size08 & 3u; rest != 0; rest--) {
        *block = 0;
        block++;
    }
    block = self->Row0c;
    for (uint32_t words = self->Width00 >> 2; words != 0; words--) {
        *reinterpret_cast<uint32_t*>(block) = 0;
        block += 4;
    }
    for (uint32_t rest = self->Width00 & 3u; rest != 0; rest--) {
        *block = 0;
        block++;
    }
    return 0;
}
GP4_IMPL(0x004e8a10, FUN_004e8a10, "thiscall(ptr[0x20]:bytes, u32[1..40], u32[1..40]) -> i32")
