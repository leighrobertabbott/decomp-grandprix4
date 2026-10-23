#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b21f0_Target { const uint32_t* Vptr00; };
struct Unknown_005b21f0 {
    uint8_t Unknown00[4];
    Unknown_005b21f0_Target* Target04;
    uint8_t Unknown08[0xf8];
};
#pragma pack(pop)

typedef void(__thiscall* Unknown_005b21f0_Slot)(Unknown_005b21f0_Target* self, uint32_t value, uint32_t* out);

// Calls virtual method 0x130 / 4 of the target object at +4 with the argument and the address of the
// argument slot itself, and returns what the method left in that slot.
// FUNCTION: GP4 0x005b21f0
uint32_t __fastcall FUN_005b21f0(Unknown_005b21f0* self, void* /*edx*/, uint32_t value) {
    Unknown_005b21f0_Target* target = self->Target04;
    reinterpret_cast<Unknown_005b21f0_Slot>(target->Vptr00[0x130 / 4])(target, value, &value);
    return value;
}
GP4_IMPL(0x005b21f0, FUN_005b21f0, "thiscall(ptr[0x100]:{4:ptr[0x20]:{0:ptr[0x200]:{0x130:u32{=0x005ac6b0}}}}, i32) -> u32")
