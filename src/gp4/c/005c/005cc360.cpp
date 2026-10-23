#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Entry_005cc360 { float Value00; uint8_t Unknown04[0x10]; };
struct Unknown_005cc360 { int16_t Index00[0x10000]; Entry_005cc360 Entries20000[0x8000]; };
#pragma pack(pop)

// Looks up the signed word at index (low 16 bits of the argument) in the word table at the start of the object:
// a negative entry yields the float constant 0x005fa0c4, otherwise the float at the start of the 0x14-byte entry
// of that number in the table at +0x20000.
// FUNCTION: GP4 0x005cc360
float __fastcall FUN_005cc360(const Unknown_005cc360* self, void* /*edx*/, uint32_t index) {
    const int16_t entry = self->Index00[index & 0xffff];
    if (entry < 0) {
        return GP4_GLOBAL(float, 0x005fa0c4);
    }
    return self->Entries20000[entry].Value00;
}
GP4_IMPL(0x005cc360, FUN_005cc360, "thiscall(ptr[0x20100]:{0*4096/2:i16[-3..3], 0x20000*8/0x14:f32[-4..4]}, u32{0,1,2,3,0x7ff,0xfff,0x10001,0xabcd0005,0xffff0fff}) -> f32")
