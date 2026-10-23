#include <gp4/gp4.h>

// Forwards its single stack argument to 0x005bd310 on the sub-object at +0x26d0 (ecx advanced by 0x26d0) and
// returns what that leaves in eax.
// FUNCTION: GP4 0x005b7900
int32_t __fastcall FUN_005b7900(void* self, void* /*edx*/, void* arg) {
    return gp4::thiscall_<0x005bd310, int32_t>((uint8_t*)self + 0x26d0, arg);
}
GP4_IMPL(0x005b7900, FUN_005b7900, "thiscall(ptr[0x2800]:{0x2710:nptr[0x20]:bytes, 0x2768:u32}, ptr[0x1c]:bytes) -> i32; emu=skip:win32 WaitForSingleObject+ReleaseMutex")
