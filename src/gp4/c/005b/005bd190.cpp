#include <gp4/gp4.h>

// Tail jump (`jmp 0x5c7b20`): forwards the object in ecx to 0x005c7b20 and returns its result.
// FUNCTION: GP4 0x005bd190
int32_t __fastcall FUN_005bd190(void* self, void* /*edx*/) {
    return gp4::thiscall_<0x005c7b20, int32_t>(self);
}
GP4_IMPL(0x005bd190, FUN_005bd190, "thiscall(ptr[0x20]:{0xc:nptr[0x84]+4:{0:u32[0..3]}}) -> i32")
