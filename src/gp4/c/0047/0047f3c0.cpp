#include <gp4/gp4.h>

// A polymorphic child object; only the vtable slot at +0x1c is used here.
struct Unknown_0047f3c0_Item {
    virtual int Slot00() = 0;
    virtual int Slot04() = 0;
    virtual int Slot08() = 0;
    virtual int Slot0c() = 0;
    virtual int Slot10() = 0;
    virtual int Slot14() = 0;
    virtual int Slot18() = 0;
    virtual int Slot1c(int arg) = 0;
};

#pragma pack(push, 1)
struct Unknown_0047f3c0 {
    uint8_t Unknown00[0xc];
    Unknown_0047f3c0_Item* Items0c[20];
    int32_t Count5c;
    uint8_t Unknown60[8];
};
#pragma pack(pop)

// Calls virtual method +0x1c with the argument 0 on each of the Count5c child objects at +0xc, in order
// (the count is read again after every call).
// FUNCTION: GP4 0x0047f3c0
void __fastcall FUN_0047f3c0(Unknown_0047f3c0* self, void* /*edx*/) {
    for (int32_t i = 0; i < self->Count5c; ++i) {
        self->Items0c[i]->Slot1c(0);
    }
}
GP4_IMPL(0x0047f3c0, FUN_0047f3c0, "thiscall(ptr[0x68]:layout=list_0047f3a0) -> void")
