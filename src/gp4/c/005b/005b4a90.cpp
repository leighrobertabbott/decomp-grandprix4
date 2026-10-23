#include <gp4/gp4.h>

// When the object pointer at 0x00b2dd0c is set, hands `index` to 0x005b6ee0 on that object with the three other
// arguments 0.
// FUNCTION: GP4 0x005b4a90
void __cdecl FUN_005b4a90(int32_t index) {
    void* object = GP4_GLOBAL(void*, 0x00b2dd0c);
    if (object != nullptr) {
        gp4::thiscall_<0x005b6ee0, void>(object, index, 0, 0, 0);
    }
}
GP4_IMPL(0x005b4a90, FUN_005b4a90, "cdecl(i32[0..8]) -> void; gfields={0x00b2dd0c:nptr[0x2800]:{0x26c8:ptr[0x40]:{0x1c:u32{=0}}}, 0x00b35afc*9/4:ptr[0x100]:{0x20:u32, 0x24:f32[-4..4], 0x28:f32[-4..4]}, 0x00b36aa4:nptr[0x40]:{0xc:nptr[0x40]:bytes}}; emu=skip:win32 GetSystemTimeAsFileTime")
