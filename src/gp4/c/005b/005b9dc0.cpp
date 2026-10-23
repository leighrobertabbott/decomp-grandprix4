#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b9dc0 {
    int32_t Value00; int32_t Value04; int32_t Value08; int32_t Value0c;
    int32_t Value10; int32_t Value14; int32_t Value18;
    uint8_t Unknown1c[0xe4];
};
#pragma pack(pop)

// Clears the first seven dwords of the object. Returns the object pointer (eax = ecx on entry).
// FUNCTION: GP4 0x005b9dc0
Unknown_005b9dc0* __fastcall FUN_005b9dc0(Unknown_005b9dc0* self, void* /*edx*/) {
    self->Value18 = 0;
    self->Value00 = 0;
    self->Value04 = 0;
    self->Value08 = 0;
    self->Value0c = 0;
    self->Value10 = 0;
    self->Value14 = 0;
    return self;
}
GP4_IMPL(0x005b9dc0, FUN_005b9dc0, "thiscall(ptr[0x100]:bytes) -> u32")
