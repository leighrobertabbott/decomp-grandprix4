#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b1ca0_Value {
    uint8_t Unknown00[4];
    uint16_t Value04;
};
struct Unknown_005b1ca0 {
    uint8_t Unknown00[0xc];
    const Unknown_005b1ca0_Value* Object0c;
};
#pragma pack(pop)

// FUNCTION: GP4 0x005b1ca0
uint32_t __fastcall FUN_005b1ca0(const Unknown_005b1ca0* self, void* /*edx*/) {
    const Unknown_005b1ca0_Value* object = self->Object0c;
    if (object == nullptr) return 0;
    // MOV AX replaces only the low word of the object pointer held in EAX.
    return (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(object)) & 0xffff0000u) |
           object->Value04;
}
GP4_IMPL(0x005b1ca0, FUN_005b1ca0, "thiscall(ptr[0x100]:{*bytes, 0xc:nptr[8]:bytes}) -> u32")
