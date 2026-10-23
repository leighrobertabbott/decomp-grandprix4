#include <gp4/gp4.h>

// Forwards its single stack argument to 0x005c8740 on the same object (ecx is passed through untouched) and
// returns whatever that leaves in eax (the result of its final ReleaseMutex call).
// FUNCTION: GP4 0x005bd310
int32_t __fastcall FUN_005bd310(void* self, void* /*edx*/, void* arg) {
    return gp4::thiscall_<0x005c8740, int32_t>(self, arg);
}
GP4_IMPL(0x005bd310, FUN_005bd310, "thiscall(ptr[0x100]:{0x40:nptr[0x20]:bytes, 0x98:u32}, ptr[0x1c]:bytes) -> i32; emu=skip:win32 WaitForSingleObject+ReleaseMutex")
