#include <gp4/gp4.h>

// When the object pointer at 0x00b2dd0c is set, tail-jumps to 0x005b6f80 on it (which releases the item
// stored at +8 of the object).
// FUNCTION: GP4 0x005b4ab0
void __cdecl FUN_005b4ab0() {
    void* object = GP4_GLOBAL(void*, 0x00b2dd0c);
    if (object != nullptr) {
        gp4::thiscall_<0x005b6f80, void>(object);
    }
}
GP4_IMPL(0x005b4ab0, FUN_005b4ab0, "cdecl() -> void; gfields={0x00b2dd0c:nptr[0x10]:{8:nptr[0x100]:{0x18:nptr[0x20]:{0:ptr[0x40]:{0x1c:u32{=0x005ceea0}}, 0xc:nptr[0x20]:{0:ptr[0x40]:{0x1c:u32{=0x005ceea0}}, 0xc:u32{=0}}}, 0x20:u32}}, 0x00b36aa4:nptr[0x40]:{0xc:nptr[0x40]:bytes}}")
