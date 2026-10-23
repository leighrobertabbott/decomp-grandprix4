#include <gp4/gp4.h>

struct Target_005ab070;
typedef int (__fastcall *Target_005ab070_Slot41)(Target_005ab070* self, void* edx, uint32_t first, uint32_t second);

#pragma pack(push, 1)
struct Target_005ab070 {
    uint32_t* Vtable00;
    uint8_t Unknown04[0x48];
    int32_t Value4c;
};
struct Unknown_005ab070 {
    uint8_t Unknown00[0x1c];
    Target_005ab070* Target1c;
    uint8_t Unknown20[0x34];
    uint16_t Word54;
    uint8_t Flag56;
    uint8_t Unknown57[0x1b];
    uint8_t Flag72;
    uint8_t Unknown73;
    int16_t Value74;
    uint8_t Unknown76[0x17];
    uint8_t Flag8d;
    uint8_t Unknown8e[0x12];
    uint16_t WordA0;
};
#pragma pack(pop)

// Stores the low word of the argument at +0x74 and, when the byte at +0x56 is 1, forwards a pair of words
// to virtual slot 0xa4 of the object at +0x1c and returns its result (otherwise 0). With the flag at +0x72
// set the pair is (word +0x54, word +0xa0), sent only while the dword at +0x4c of that object is 1;
// without it the pair is (word +0x54, the argument) and is sent only while the byte at +0x8d is clear.
// The first word is loaded into the low half of the register that still holds `this` (flag +0x72 set) or
// the argument (otherwise), so the dword pushed for it carries that register's upper 16 bits.
// FUNCTION: GP4 0x005ab070
int32_t __fastcall FUN_005ab070(Unknown_005ab070* self, void* /*edx*/, int32_t value) {
    uint8_t flag = self->Flag56;
    self->Value74 = static_cast<int16_t>(value);
    if (flag == 1) {
        if (self->Flag72 == 1) {
            Target_005ab070* target = self->Target1c;
            if (target->Value4c == 1) {
                uint32_t first = (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(self)) & 0xffff0000u) | self->Word54;
                uint32_t second = self->WordA0;
                Target_005ab070_Slot41 method = reinterpret_cast<Target_005ab070_Slot41>(target->Vtable00[0xa4 / 4]);
                return method(target, nullptr, first, second);
            }
        } else if (self->Flag8d == 0) {
            Target_005ab070* target = self->Target1c;
            uint32_t first = (static_cast<uint32_t>(value) & 0xffff0000u) | self->Word54;
            Target_005ab070_Slot41 method = reinterpret_cast<Target_005ab070_Slot41>(target->Vtable00[0xa4 / 4]);
            return method(target, nullptr, first, static_cast<uint32_t>(value));
        }
    }
    return 0;
}
GP4_IMPL(0x005ab070, FUN_005ab070, "thiscall(ptr[0x100]:{0x1c:ptr[0x60]:{0:ptr[0xb0]:{0xa4:u32{=0x005a82a0}}, 0x4c:i32{=0,1,1}}, 0x54:u16, 0x56:u8{=0,1,1}, 0x72:u8{=0,1,1}, 0x8d:u8{=0,1}, 0xa0:u16}, i32) -> i32")
