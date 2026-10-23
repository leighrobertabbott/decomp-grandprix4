#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d0910 {
    uint8_t Unknown00[0x10];
    uint32_t Kind10;
    uint8_t Unknown14[0x4];
    uint32_t Value18;
    uint8_t Unknown1c[0x34];
    uint32_t Value50;
    uint8_t Unknown54[0x10];
    uint32_t Value64;
    uint8_t Unknown68[0xc];
    uint32_t Value74;
};
#pragma pack(pop)

// Appends the non-zero link values the record names for its kind (+0x10) to the dword list at `out`, and
// returns the advanced list pointer: kinds 0xe/0xf add +0x64; 0x10/0x13 add +0x64 then +0x74; 0x14 adds +0x64
// then +0x50; 0x1d adds +0x18; every other kind adds nothing. `ret 4`.
// FUNCTION: GP4 0x005d0910
uint32_t* __fastcall FUN_005d0910(Unknown_005d0910* self, void* /*edx*/, uint32_t* out) {
    switch (self->Kind10) {
    case 0xe:
    case 0xf:
        if (self->Value64 != 0) {
            *out = self->Value64;
            return out + 1;
        }
        return out;
    case 0x10:
    case 0x13:
        if (self->Value64 != 0) {
            *out = self->Value64;
            out = out + 1;
        }
        if (self->Value74 != 0) {
            *out = self->Value74;
            out = out + 1;
        }
        return out;
    case 0x14:
        if (self->Value64 != 0) {
            *out = self->Value64;
            out = out + 1;
        }
        if (self->Value50 != 0) {
            *out = self->Value50;
            out = out + 1;
        }
        return out;
    case 0x1d:
        if (self->Value18 != 0) {
            *out = self->Value18;
            return out + 1;
        }
        return out;
    default:
        return out;
    }
}
GP4_IMPL(0x005d0910, FUN_005d0910,
         "thiscall(ptr[0x80]:{0x10:u32{0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x15,0x1c,0x1d,0x1e}, 0x18:u32{=0,0x1234}, 0x50:u32{=0,0x2345}, 0x64:u32{=0,0x3456}, 0x74:u32{=0,0x4567}}, ptr[0x20]:bytes) -> u32")
