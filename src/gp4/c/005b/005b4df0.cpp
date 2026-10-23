#include <gp4/gp4.h>

// When the object pointer at 0x00b2dd0c is set, forwards both arguments to 0x005b7aa0 on it.
// FUNCTION: GP4 0x005b4df0
void __cdecl FUN_005b4df0(int32_t first, int32_t second) {
    void* object = GP4_GLOBAL(void*, 0x00b2dd0c);
    if (object != nullptr) {
        gp4::thiscall_<0x005b7aa0, void>(object, first, second);
    }
}
GP4_IMPL(0x005b4df0, FUN_005b4df0, "cdecl(i32, i32) -> void; gfields={0x00b2dd0c:nptr[0x2800]:bytes}")
