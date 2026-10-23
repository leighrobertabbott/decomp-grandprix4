#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005aed60 {
    uint8_t Unknown00[0x18];
    uint8_t* Current18;
    uint8_t Index1C;
    uint8_t Unknown1D[3];
    uint8_t* Records20;
};
#pragma pack(pop)

// Selects record `index` of the table at +0x20 (records are 0x10 bytes apiece): stores the index byte
// at +0x1c and the address of that record at +0x18 (`ret 4`). Only the low byte of the argument is
// used, but eax still holds the whole argument dword on return and a caller reads it, so the argument
// is handed back.
// FUNCTION: GP4 0x005aed60
uint32_t __fastcall FUN_005aed60(Unknown_005aed60* self, void* /*edx*/, uint32_t index) {
    self->Index1C = static_cast<uint8_t>(index);
    self->Current18 = self->Records20 + (index & 0xff) * 0x10;
    return index;
}
GP4_IMPL(0x005aed60, FUN_005aed60, "thiscall(ptr[0x40]:bytes, i32) -> u32")
