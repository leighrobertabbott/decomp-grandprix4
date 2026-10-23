#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c7920 { int32_t Value00; int32_t Value04; int32_t Value08; int32_t Value0c; int32_t Value10; uint8_t Unknown14[0xec]; };
#pragma pack(pop)

// Initialises the object: first dword 0x20, the next four dwords 0. Returns the object pointer
// (eax = ecx on entry).
// FUNCTION: GP4 0x005c7920
Unknown_005c7920* __fastcall FUN_005c7920(Unknown_005c7920* self, void* /*edx*/) {
    self->Value00 = 0x20;
    self->Value04 = 0;
    self->Value08 = 0;
    self->Value0c = 0;
    self->Value10 = 0;
    return self;
}
GP4_IMPL(0x005c7920, FUN_005c7920, "thiscall(ptr[0x100]:bytes) -> u32")
