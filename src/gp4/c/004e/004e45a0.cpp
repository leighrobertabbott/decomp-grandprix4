#include <gp4/gp4.h>

typedef void*(__stdcall* GetProcessHeap_t)();
typedef void*(__stdcall* HeapAlloc_t)(void* heap, uint32_t flags, uint32_t bytes);

#pragma pack(push, 1)
struct Unknown_004e45a0 {
    int32_t Count00;
    uint32_t* Block04;
    uint32_t* Block08;
    int32_t Value0c;
};
#pragma pack(pop)

// Initialises a table of `count` entries: stores the two arguments (+0xc = first, +0 = count), allocates
// count*16 bytes at +8 and count*4 bytes at +4 from the process heap, then zeroes the first dword of
// every entry of both blocks. Always returns 0; the allocations are not checked.
// FUNCTION: GP4 0x004e45a0
int32_t __fastcall FUN_004e45a0(Unknown_004e45a0* self, void* /*edx*/, int32_t value, int32_t count) {
    self->Value0c = value;
    self->Count00 = count;
    self->Block08 = static_cast<uint32_t*>(
        GP4_IAT(HeapAlloc_t, 0x005f02a8)(GP4_IAT(GetProcessHeap_t, 0x005f02a4)(), 0, static_cast<uint32_t>(count) << 4));
    self->Block04 = static_cast<uint32_t*>(
        GP4_IAT(HeapAlloc_t, 0x005f02a8)(GP4_IAT(GetProcessHeap_t, 0x005f02a4)(), 0, static_cast<uint32_t>(self->Count00) << 2));
    int32_t i = 0;
    if (0 < self->Count00) {
        do {
            i++;
            self->Block04[i - 1] = 0;
            self->Block08[i - 1] = 0;
        } while (i < self->Count00);
    }
    return 0;
}
GP4_IMPL(0x004e45a0, FUN_004e45a0, "thiscall(ptr[0x20]:bytes, i32, i32[-2..40]) -> i32")
