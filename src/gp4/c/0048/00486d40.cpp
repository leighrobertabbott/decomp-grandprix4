#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_00486d40 {
    uint8_t Unknown00[0x28];
    const char* Name28;
    uint8_t Unknown2c[0x88];
    uint32_t Value_b4[3];
    uint32_t Value_c0[3];
};
#pragma pack(pop)

// Copies two 3-dword entries into the object: +0xb4 gets entry `team` of the table at 0x00643b20 (12 bytes
// each) and +0xc0 gets entry team*4 + `variant` of the table at 0x00643b48. `team` is the low byte of the first
// argument, except that a name starting with "mclaren" (compared case-insensitively with _strnicmp, name
// pointer at +0x28) selects entry 2 for the first table (the second table still uses the caller's team).
// FUNCTION: GP4 0x00486d40
void __fastcall FUN_00486d40(Unknown_00486d40* self, void* /*edx*/, uint32_t team, uint32_t variant) {
    uint32_t firstIndex = team & 0xff;
    if (gp4::cdecl_<0x005eb150, int32_t>(self->Name28, &GP4_ARRAY(const char, 0x00644eb8)[0], 7) == 0) {
        firstIndex = 2;
    }
    const uint32_t* first = reinterpret_cast<const uint32_t*>(&GP4_ARRAY(uint8_t, 0x00643b20)[firstIndex * 12]);
    const uint32_t* second = reinterpret_cast<const uint32_t*>(
        &GP4_ARRAY(uint8_t, 0x00643b48)[((variant & 0xff) + (team & 0xff) * 4) * 12]);
    for (int i = 0; i < 3; i++) {
        self->Value_b4[i] = first[i];
        self->Value_c0[i] = second[i];
    }
}
GP4_IMPL(0x00486d40, FUN_00486d40, "thiscall(ptr[0xe0]:{0x28:ptr[16]:{0:u32{=0x616c636d,0x616c634d,0x12345678}, 4:u32{=0x006e6572,0x006e6552,0}}}, u32{=0,1,2,3,4,5,0x100,0x102,0x203}, u32{=0,1,2,3,0x100,0x302}) -> void")
