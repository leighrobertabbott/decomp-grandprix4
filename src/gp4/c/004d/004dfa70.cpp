#include <gp4/gp4.h>
#include <gp4/x87.h>

typedef void*(__stdcall* GetProcessHeap_t)(void);
typedef void*(__stdcall* HeapAlloc_t)(void* heap, uint32_t flags, uint32_t bytes);

#pragma pack(push, 1)
struct Unknown_004dfa70 {
    uint8_t Unknown00[4];
    void* Buffer04;
    void* Buffer08;
    uint8_t Unknown0c[0x14];
    const int32_t* Count20;
    uint8_t Unknown24[0x24];
    int32_t Value48;
    int32_t Value4c;
    int32_t Value50;
};
#pragma pack(pop)

// Stores the four arguments (count pointer at +0x20, values at +0x48, +0x4c, +0x50) and allocates two buffers
// from the process heap, each (ftol(float 0x006627f4) + 4) * *count * 8 bytes, into +4 and +8. The float goes
// through the CRT's float-to-int routine 0x005daabc on the x87 stack.
// FUNCTION: GP4 0x004dfa70
void __fastcall FUN_004dfa70(Unknown_004dfa70* self, void* /*edx*/, const int32_t* count, int32_t value48, int32_t value4c, int32_t value50) {
    using namespace gp4::x87;
    self->Count20 = count;
    self->Value48 = value48;
    self->Value4c = value4c;
    self->Value50 = value50;

    gp4::Regs c = {};
    c.st_in = 1;
    set_in_st(c, 0, ext_f32(GP4_GLOBAL(float, 0x006627f4)));
    gp4::call_regs(0x005daabc, c);
    uint32_t bytes = ((c.eax + 4u) * static_cast<uint32_t>(*count)) << 3;
    void* heap = GP4_IAT(GetProcessHeap_t, 0x005f02a4)();
    self->Buffer04 = GP4_IAT(HeapAlloc_t, 0x005f02a8)(heap, 0, bytes);

    gp4::Regs d = {};
    d.st_in = 1;
    set_in_st(d, 0, ext_f32(GP4_GLOBAL(float, 0x006627f4)));
    gp4::call_regs(0x005daabc, d);
    bytes = ((d.eax + 4u) * static_cast<uint32_t>(*count)) << 3;
    heap = GP4_IAT(GetProcessHeap_t, 0x005f02a4)();
    self->Buffer08 = GP4_IAT(HeapAlloc_t, 0x005f02a8)(heap, 0, bytes);
}
GP4_IMPL(0x004dfa70, FUN_004dfa70, "thiscall(ptr[0x58]:bytes, ptr[8]:i32[0..100], i32, i32, i32) -> void; gfields={0x006627f4:f32[0..100]}")
