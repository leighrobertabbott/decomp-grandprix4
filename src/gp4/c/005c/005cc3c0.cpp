#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cc3c0_Record { float Value00; float Value04; float Value08; float Value0c; float Value10; };
struct Unknown_005cc3c0 { int16_t Slots00[0x10000]; Unknown_005cc3c0_Record Records20000[1]; };
#pragma pack(pop)

// Looks up the record slot for the index (low 16 bits of the argument) in the word table at the start of
// the object; a negative slot returns the default float at 0x005fa0c4, otherwise the float at +0x10 of the
// 20-byte record (records start at +0x20000).
// FUNCTION: GP4 0x005cc3c0
float __fastcall FUN_005cc3c0(Unknown_005cc3c0* self, void* /*edx*/, uint32_t index) {
    int16_t slot = self->Slots00[index & 0xffff];
    if (slot < 0) {
        return GP4_GLOBAL(float, 0x005fa0c4);
    }
    return self->Records20000[slot].Value10;
}
GP4_IMPL(0x005cc3c0, FUN_005cc3c0, "thiscall(ptr[0x20080]:{0*4/2:i16[-1..3], 0x20000*4/0x14:f32, 0x20004*4/0x14:f32, 0x20008*4/0x14:f32, 0x2000c*4/0x14:f32, 0x20010*4/0x14:f32}, u32{=0,1,2,3,0x10000,0x10003,0xffff0001}) -> f32")
