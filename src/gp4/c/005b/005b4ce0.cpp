#include <gp4/gp4.h>

// When the object pointer at 0x00b2dd0c is set, returns what 0x005b78d0 gives for `index`
// (0x11 for an index above 0xffff, else the dword at +0x30 of that slot's object, or 0); 0 otherwise.
// FUNCTION: GP4 0x005b4ce0
uint32_t __cdecl FUN_005b4ce0(uint32_t index) {
    if (GP4_GLOBAL(void*, 0x00b2dd0c) == nullptr) {
        return 0;
    }
    return gp4::stdcall_<0x005b78d0, uint32_t>(index);
}
GP4_IMPL(0x005b4ce0, FUN_005b4ce0, "cdecl(u32{=0,1,2,3,0x10000,0x20000,0x80000000,0xffff0000}) -> u32; gfields={0x00b2dd0c:nptr[0x58]:bytes, 0x00b3d52c*4/4:nptr[0x40]:{0x30:i32{=0,5,0x11}}}")
