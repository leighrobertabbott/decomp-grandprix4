#include <gp4/gp4.h>

// Forwards its four stack arguments to the CRT fread (0x005dc726: buffer, size, count, FILE*) and
// returns its result. The FILE is a buffered read stream with enough bytes left to satisfy the
// request, so the stream is served from its buffer.
// FUNCTION: GP4 0x0046b390
int __stdcall FUN_0046b390(int buffer, int size, int count, int file) {
    return gp4::cdecl_<0x005dc726, int>(buffer, size, count, file);
}
GP4_IMPL(0x0046b390, FUN_0046b390, "stdcall(ptr[0x100]:bytes, i32[1..8], i32[1..8], ptr[0x40]:{0:ptr[0x100]:bytes, 4:i32[64..200], 0xc:u32{=0x108,0x109,0x10c}, 0x18:u32[0x100..0x1000]}) -> i32")
