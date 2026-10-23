#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_0044f5e0 { uint8_t Unknown00[0x24f]; char Text24f[0x104]; };
#pragma pack(pop)

// Calls 0x0044f4f0 on the same object with the text at +0x24f as its argument (ecx is passed through untouched).
// FUNCTION: GP4 0x0044f5e0
void __fastcall FUN_0044f5e0(Unknown_0044f5e0* self, void* /*edx*/) {
    gp4::thiscall_<0x0044f4f0, void>(self, self->Text24f);
}
GP4_IMPL(0x0044f5e0, FUN_0044f5e0, "thiscall(ptr[0x400]:{0x24f*100/1:u8{=0,0,0x41,0x42,0x2e,0x5c,0x3a}}) -> void; emu=skip:win32 GetFullPathNameA")
