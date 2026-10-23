#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005aee60_Record {
    uint8_t Unknown00[8];
    uint8_t* Cells08;
    uint8_t Unknown0c[4];
};
struct Unknown_005aee60 {
    uint8_t Unknown00[0x20];
    Unknown_005aee60_Record* Records20;
};
#pragma pack(pop)

// Stores a byte into the byte table of one record: records are 0x10 bytes apiece (array at +0x20 of the
// object), each holds a pointer at +8 to bytes; byte `offset` becomes `value` / 50 (signed).
// FUNCTION: GP4 0x005aee60
void __fastcall FUN_005aee60(Unknown_005aee60* self, void* /*edx*/, int32_t record, int32_t offset, int32_t value) {
    self->Records20[record].Cells08[offset] = static_cast<uint8_t>(value / 50);
}
GP4_IMPL(0x005aee60, FUN_005aee60, "thiscall(ptr[0x40]:{0x20:ptr[0x100]:{0x8*4/0x10:ptr[0x40]:bytes}}, i32[0..3], i32[0..0x20], i32) -> void")
