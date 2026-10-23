#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cbd40 {
    uint8_t Unknown00[4];
    uint32_t Value04;
    uint32_t Index08;
    uint8_t Unknown0c[0xc];
    uint8_t Byte18;
    uint8_t Unknown19[0xe7];
};
#pragma pack(pop)

// Stores the byte argument at +0x18 and, when the second byte argument is non-zero, queues a
// record (kind 9, the index at +8, the address of the stored byte, the per-index value from the
// table at 0x00b2f494, and the dword at +4) through 0x005b7bf0, called with ecx = the object at
// 0x00b2ea18. The third stack dword is unused.
// FUNCTION: GP4 0x005cbd40
void __fastcall FUN_005cbd40(Unknown_005cbd40* self, void* /*edx*/, uint8_t value, uint8_t notify, int32_t /*unused*/) {
    self->Byte18 = value;
    if (notify != 0) {
        uint32_t index = self->Index08;
        gp4::thiscall_<0x005b7bf0, uint32_t>((void*)0x00b2ea18, 9, index, (uint32_t)(uintptr_t)&self->Byte18,
                                             GP4_ARRAY(uint32_t, 0x00b2f494)[index], self->Value04);
    }
}
GP4_IMPL(0x005cbd40, FUN_005cbd40, "thiscall(ptr[0x100]:{8:u32[0..15], 4:u32}, u32[0..255], u32{=0,1,2}, i32) -> void; globals=fuzz:i32")
