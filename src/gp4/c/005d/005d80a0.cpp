#include <gp4/gp4.h>

// Abstract view of the embedded member at +0x120: only the call through vtable slot 14 (+0x38) matters here.
struct Member_005d80a0 {
    virtual void Slot00() = 0;
    virtual void Slot01() = 0;
    virtual void Slot02() = 0;
    virtual void Slot03() = 0;
    virtual void Slot04() = 0;
    virtual void Slot05() = 0;
    virtual void Slot06() = 0;
    virtual void Slot07() = 0;
    virtual void Slot08() = 0;
    virtual void Slot09() = 0;
    virtual void Slot0a() = 0;
    virtual void Slot0b() = 0;
    virtual void Slot0c() = 0;
    virtual void Slot0d() = 0;
    virtual void Slot0e(int32_t first, int32_t second) = 0;
};

#pragma pack(push, 1)
struct Unknown_005d80a0 {
    uint8_t Unknown00[0x120];
    uint32_t Member120Vptr;
    uint8_t Unknown124[0x5f4];
    int32_t Value718;
    int32_t Value71c;
    uint8_t Unknown720[0x20];
};
#pragma pack(pop)

// Stores the first argument at +0x71c (and at +0x718 when the low byte of the second is nonzero), then calls
// virtual slot 14 (+0x38) of the member at +0x120 with both arguments (the second as a full dword).
// FUNCTION: GP4 0x005d80a0
void __fastcall FUN_005d80a0(Unknown_005d80a0* self, void* /*edx*/, int32_t first, int32_t second) {
    if ((uint8_t)second != 0) {
        self->Value718 = first;
    }
    self->Value71c = first;
    Member_005d80a0* member = (Member_005d80a0*)((uint8_t*)self + 0x120);
    member->Slot0e(first, second);
}
GP4_IMPL(0x005d80a0, FUN_005d80a0, "thiscall(ptr[0x740]:{0x120:ptr[0x40]:{0x38:u32{=0x005c8c40,0x005da5c0}}}, i32, u32{0,0,1,0x100,0x1ff,0x80}) -> void")
