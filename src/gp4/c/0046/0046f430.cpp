#include <gp4/gp4.h>

// Lower-cases the zero-terminated string in place: every character from 'A' to 'Z' gets 0x20 added.
// FUNCTION: GP4 0x0046f430
void __cdecl FUN_0046f430(char* text) {
    char* p = text;
    while (*p != 0) {
        char c = *p;
        if (c >= 'A' && c <= 'Z') {
            *p = static_cast<char>(c + 0x20);
        }
        p++;
    }
}
GP4_IMPL(0x0046f430, FUN_0046f430, "cdecl(ptr[0x40]:u8{0,0x41,0x5a,0x40,0x5b,0x61,0x80,0xc1,0x20}) -> void")
