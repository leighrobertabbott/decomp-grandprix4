#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d1da0 {
    int32_t Value00; int32_t Value04; uint8_t Flag08; uint8_t Unknown09[3];
    int32_t Value0c; int32_t Value10;
    uint8_t Unknown14[0xec];
};
#pragma pack(pop)

// Initialises the object with the stack argument at +4 and zeros elsewhere (+0, +8 byte, +0xc, +0x10)
// (`ret 4`). Returns the object pointer (eax = ecx on entry).
// FUNCTION: GP4 0x005d1da0
Unknown_005d1da0* __fastcall FUN_005d1da0(Unknown_005d1da0* self, void* /*edx*/, int32_t value) {
    self->Value0c = 0;
    self->Value10 = 0;
    self->Value00 = 0;
    self->Value04 = value;
    self->Flag08 = 0;
    return self;
}
GP4_IMPL(0x005d1da0, FUN_005d1da0, "thiscall(ptr[0x100]:bytes, i32) -> u32")
