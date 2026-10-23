#include <gp4/gp4.h>

// When the flag byte at 0x00aa3570 is set, runs 0x005b4ab0 and clears the flag.
// FUNCTION: GP4 0x004fe010
void __cdecl FUN_004fe010() {
    if (GP4_GLOBAL(uint8_t, 0x00aa3570) != 0) {
        gp4::cdecl_<0x005b4ab0, void>();
        GP4_GLOBAL(uint8_t, 0x00aa3570) = 0;
    }
}
GP4_IMPL(0x004fe010, FUN_004fe010, "cdecl() -> void; gfields={0x00aa3570:u8{=0,1}, 0x00b2dd0c:nptr[0x10]:{8:nptr[0x100]:{0x18:nptr[0x20]:{0:ptr[0x40]:{0x1c:u32{=0x005ceea0}}, 0xc:nptr[0x20]:{0:ptr[0x40]:{0x1c:u32{=0x005ceea0}}, 0xc:u32{=0}}}, 0x20:u32}}, 0x00b36aa4:nptr[0x40]:{0xc:nptr[0x40]:bytes}}")
