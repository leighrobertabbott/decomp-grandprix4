#include <gp4/gp4.h>

// Tail jump (`jmp 0x5c7af0`): forwards the object in ecx to 0x005c7af0 and returns its result.
// FUNCTION: GP4 0x005bd180
int32_t __fastcall FUN_005bd180(void* self, void* /*edx*/) {
    return gp4::thiscall_<0x005c7af0, int32_t>(self);
}
GP4_IMPL(0x005bd180, FUN_005bd180, "thiscall(ptr[0x40]:{4:ptr[0x20]:com=IDirectInputDevice8A, 8:ptr[0x84]:{4:nptr[0x84]+4:{0:u32[0..3]}}}) -> i32")
