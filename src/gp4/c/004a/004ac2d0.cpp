#include <gp4/gp4.h>

// Appends `text` followed by the two-byte line terminator at 0x0063e31c to the log file "log.txt". The first call
// deletes the old file (CRT 0x005ddaa4); each call opens it (0x005e9d87 with flags 0x101, mode 0x180), seeks to
// the end (0x005e448d, offset 0, origin 2), writes the string (strlen bytes) and the terminator (0x005e37f7) and
// closes it (0x005e35b5).
// FUNCTION: GP4 0x004ac2d0
void __cdecl FUN_004ac2d0(const char* text) {
    if (GP4_GLOBAL(uint32_t, 0x00a64f34) == 0) {
        gp4::cdecl_<0x005ddaa4, int>(GP4_ARRAY(const char, 0x0064bcf8));
        GP4_GLOBAL(uint32_t, 0x00a64f34) = 1;
    }
    int file = gp4::cdecl_<0x005e9d87, int>(GP4_ARRAY(const char, 0x0064bcf8), 0x101, 0x180);
    gp4::cdecl_<0x005e448d, int>(file, 0, 2);
    uint32_t length = 0;
    while (text[length] != 0) {
        length++;
    }
    gp4::cdecl_<0x005e37f7, int>(file, text, length);
    gp4::cdecl_<0x005e37f7, int>(file, GP4_ARRAY(const char, 0x0063e31c), 2);
    gp4::cdecl_<0x005e35b5, int>(file);
}

GP4_IMPL(0x004ac2d0, FUN_004ac2d0, "cdecl(ptr[0x20]:{0:u8{=0x61,0x62,0}, 1:u8{=0x63,0x64,0}, 2:u8{=0x65,0}}) -> void; gfields={0x00a64f34:u32{=0,1}}; emu=skip:win32 GetFileType")
