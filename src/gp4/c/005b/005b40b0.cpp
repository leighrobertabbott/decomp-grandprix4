#include <gp4/gp4.h>

struct Unknown_005b40b0;

#pragma pack(push, 1)
struct Target_005b40b0 { const uint32_t* Vptr00; };
struct Unknown_005b40b0 {
    uint8_t Unknown00[0x48];
    int32_t Value48;
    uint8_t Unknown4c[0x184];
    Target_005b40b0* Target1d0;
    uint8_t Unknown1d4[0x2c];
};
#pragma pack(pop)

// The method is entered with ecx = vtable pointer, edx = the argument and the stack (target, argument, 0).
typedef int32_t(__fastcall* Slot_005b40b0)(const uint32_t* vtable, void* edx, Target_005b40b0* target, int32_t value,
                                           int32_t zero);

// When the object at +0x1d0 exists: calls its virtual method at vtable +0x2c with (object, value, 0), stores the
// value at +0x48 and returns 0; returns 1 when there is no object (`ret 4`).
// FUNCTION: GP4 0x005b40b0
int32_t __fastcall FUN_005b40b0(Unknown_005b40b0* self, void* /*edx*/, int32_t value) {
    Target_005b40b0* target = self->Target1d0;
    if (target != nullptr) {
        const uint32_t* vtable = target->Vptr00;
        ((Slot_005b40b0)vtable[0x2c / 4])(vtable, (void*)value, target, value, 0);
        self->Value48 = value;
        return 0;
    }
    return 1;
}
GP4_IMPL(0x005b40b0, FUN_005b40b0, "thiscall(ptr[0x200]:{0x1d0:nptr[0x20]:{0:ptr[0x100]:{0x2c:u32{=0x004d4c70,0x004d4c90}}}}, i32) -> i32")
