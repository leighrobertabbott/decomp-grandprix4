#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Record3c_0045b1e0 {
    uint8_t Unknown00[0x38];
    uint8_t Flag38;
    uint8_t Unknown39[3];
};
struct Record94_0045b1e0 {
    uint8_t Unknown00[0x3c];
    float Value3c;
    float Value40;
    float Value44;
    uint8_t Unknown48[0x49];
    uint8_t Flag91;
    uint8_t Unknown92[2];
};
struct Table_0045b1e0 {
    uint8_t Unknown00[4];
    Record3c_0045b1e0* Records04;
    Record94_0045b1e0* Records08;
};
struct Unknown_0045b1e0 {
    uint8_t Unknown00[8];
    Table_0045b1e0* Table08;
    int32_t Index0c;
};
#pragma pack(pop)

// Stores three floats into the 0x94-byte record selected by the index at +0xc (record array reached through the
// table pointer at +8) at +0x3c/+0x40/+0x44 and clears its byte flag at +0x91; also clears the byte at +0x38 of
// the matching 0x3c-byte record of the table's other array (at table +4).
// FUNCTION: GP4 0x0045b1e0
void __fastcall FUN_0045b1e0(Unknown_0045b1e0* self, void* /*edx*/, float a, float b, float c) {
    self->Table08->Records08[self->Index0c].Value3c = a;
    self->Table08->Records08[self->Index0c].Value40 = b;
    self->Table08->Records08[self->Index0c].Value44 = c;
    self->Table08->Records08[self->Index0c].Flag91 = 0;
    self->Table08->Records04[self->Index0c].Flag38 = 0;
}
GP4_IMPL(0x0045b1e0, FUN_0045b1e0, "thiscall(ptr[0x10]:{8:ptr[0x10]:{4:ptr[0x100]:bytes, 8:ptr[0x300]:bytes}, 0xc:i32[0..3]}, f32, f32, f32) -> void")
