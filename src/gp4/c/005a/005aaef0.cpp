#include <gp4/gp4.h>

struct Unknown_005aaef0;

#pragma pack(push, 1)
struct Device_005aaef0 {
    uint32_t* Vtable00;
    uint8_t Unknown04[0xfc];
};
struct Unknown_005aaef0 {
    uint8_t Unknown00[0x1c];
    Device_005aaef0* Device1c;
    uint8_t Unknown20[0x34];
    uint16_t Word54;
    uint8_t Flag56;
    uint8_t Unknown57[0xd];
    int32_t Value64;
    int32_t Value68;
    uint8_t Unknown6c[4];
    uint16_t Word70;
    uint8_t Unknown72[0x8e];
};
#pragma pack(pop)

typedef int(__fastcall* Slot134)(Device_005aaef0* self, void* /*edx*/, uint32_t first, int32_t second, int32_t third);
typedef int(__fastcall* Slot40)(Device_005aaef0* self, void* /*edx*/, uint32_t first, int32_t second, int32_t third);

// Stores the two stack arguments at +0x64 and +0x68. When the byte at +0x56 is 1 they go on to the
// object at +0x1c: through virtual slot 0x134 (with the word at +0x54) when the word at +0x70 is
// 0xffff, otherwise through virtual slot 0x40 (with the word at +0x70); returns the method's
// result, else 0. The word is loaded into the low half of a register that still holds other
// bits, so the first argument carries the upper 16 bits of the object's address (slot 0x134) or
// of the first stack argument (slot 0x40).
// FUNCTION: GP4 0x005aaef0
int __fastcall FUN_005aaef0(Unknown_005aaef0* self, void* /*edx*/, int32_t first, int32_t second) {
    self->Value64 = first;
    self->Value68 = second;
    if (self->Flag56 != 1) {
        return 0;
    }
    uint16_t word = self->Word70;
    Device_005aaef0* dev = self->Device1c;
    if (word == 0xffff) {
        uint32_t arg = ((uint32_t)(uintptr_t)self & 0xffff0000u) | self->Word54;
        return ((Slot134)dev->Vtable00[0x134 / 4])(dev, 0, arg, first, second);
    }
    uint32_t arg = ((uint32_t)first & 0xffff0000u) | word;
    return ((Slot40)dev->Vtable00[0x40 / 4])(dev, 0, arg, first, second);
}
GP4_IMPL(0x005aaef0, FUN_005aaef0, "thiscall(ptr[0x100]:{0x1c:ptr[0x100]:{0:ptr[0x140]:{0x40:u32{=0x005a8350}, 0x134:u32{=0x005a9d40}}}, 0x54:u16, 0x56:u8{0,1}, 0x70:u16{=0,1,2,0xffff}}, u32, u32) -> i32")
