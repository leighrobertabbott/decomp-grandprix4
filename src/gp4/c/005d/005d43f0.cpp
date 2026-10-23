#include <gp4/gp4.h>

// Forwards (tail jump) to 0x005da780 on the sub-object at +0xe0: ecx is advanced by 0xe0 and nothing else changes.
// FUNCTION: GP4 0x005d43f0
void __fastcall FUN_005d43f0(void* self, void* /*edx*/) {
    gp4::thiscall_<0x005da780, void>((uint8_t*)self + 0xe0);
}
GP4_IMPL(0x005d43f0, FUN_005d43f0, "thiscall(ptr[0x140]:bytes) -> void")
