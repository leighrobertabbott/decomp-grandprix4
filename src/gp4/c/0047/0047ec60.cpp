#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_0047ec60 { uint8_t Unknown00[4]; const uint8_t* Data04; uint32_t Length08; };
#pragma pack(pop)

// Compares the substring [pos, pos + n) of the counted string at `self` (clamped to the string end) with the
// first n2 bytes of `other`: the shape of std::string::compare(pos, n, const char*, n2). Throws (via
// 0x005ec3ec, "invalid string position") when pos is past the end.
// FUNCTION: GP4 0x0047ec60
int32_t __fastcall FUN_0047ec60(Unknown_0047ec60* self, void* /*edx*/, uint32_t pos, uint32_t n, const uint8_t* other, uint32_t n2) {
    if (self->Length08 < pos) {
        gp4::cdecl_<0x005ec3ec, void>();
    }
    uint32_t available = self->Length08 - pos;
    if (available < n) {
        n = available;
    }
    uint32_t count = n;
    if (n2 <= n) {
        count = n2;
    }
    const uint8_t* mine = (self->Data04 == nullptr) ? nullptr : self->Data04 + pos;
    int32_t result = 0;
    while (count != 0) {
        uint8_t a = *mine;
        uint8_t b = *other;
        ++mine;
        ++other;
        --count;
        if (a != b) {
            result = (a < b) ? -1 : 1;
            break;
        }
    }
    if (result == 0) {
        if (n < n2) {
            return -1;
        }
        result = (n != n2) ? 1 : 0;
    }
    return result;
}

GP4_IMPL(0x0047ec60, FUN_0047ec60, "thiscall(ptr[0x10]:{4:ptr[0x40]:u8{=0x61,0x61,0x62}, 8:u32{=3,4,5,8}}, u32{=0,1,2,3,3,4,9}, u32{=0,1,2,3,5,0x10}, ptr[0x40]:u8{=0x61,0x61,0x62}, u32{=0,1,2,3,4,5,8}) -> i32; emu=skip:win32 RaiseException")
