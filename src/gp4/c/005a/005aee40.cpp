#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005aee40_Record {
    uint8_t Unknown00[4];
    uint8_t* Cells04;
    uint8_t Unknown08[8];
};
struct Unknown_005aee40 {
    uint8_t Unknown00[0x20];
    Unknown_005aee40_Record* Records20;
};
#pragma pack(pop)

// Stores a byte into the cell table of one record: records are 0x10 bytes apiece (array at +0x20 of the
// object), each holds a pointer at +4 to cells of four bytes, and the byte goes to offset 1 of the cell.
// FUNCTION: GP4 0x005aee40
void __fastcall FUN_005aee40(Unknown_005aee40* self, void* /*edx*/, int32_t record, int32_t cell, uint32_t value) {
    self->Records20[record].Cells04[1 + cell * 4] = static_cast<uint8_t>(value);
}
GP4_IMPL(0x005aee40, FUN_005aee40, "thiscall(ptr[0x40]:{0x20:ptr[0x40]:{4:ptr[0x40]:bytes, 0x14:ptr[0x40]:bytes, 0x24:ptr[0x40]:bytes, 0x34:ptr[0x40]:bytes}}, i32[0..3], i32[0..7], i32) -> void")
