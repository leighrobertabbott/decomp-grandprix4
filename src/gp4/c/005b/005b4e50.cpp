#include <gp4/gp4.h>

// When the object pointer at 0x00b2dd0c is set, returns what 0x005b7b20 gives for `index`
// (the dword at +0x54 of that slot's node); 0 otherwise.
// FUNCTION: GP4 0x005b4e50
int32_t __cdecl FUN_005b4e50(int32_t index) {
    void* object = GP4_GLOBAL(void*, 0x00b2dd0c);
    if (object != nullptr) {
        return gp4::stdcall_<0x005b7b20, int32_t>(index);
    }
    return 0;
}
GP4_IMPL(0x005b4e50, FUN_005b4e50, "cdecl(i32[0..15]) -> i32; gfields={0x00b2dd0c:nptr[0x58]:bytes, 0x00b35afc*16/4:ptr[0x100]:bytes}")
