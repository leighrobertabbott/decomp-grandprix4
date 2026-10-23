#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_0050a280 {
    uint32_t Unknown00;
    uint32_t One04;
    uint32_t One08;
    uint32_t One0c;
    uint8_t Unknown10[0x24];
    uint32_t Vector34[3];
    uint8_t Result40[0xc];
    uint32_t Value4c;
    uint8_t Unknown50[0x18];
};
#pragma pack(pop)

// Initialises a 0x68-byte record: zeroes it, stores `first` at +0, 1.0f at +4/+8/+0xc, calls the D3DX thunk
// 0x0055bad9 (stdcall) with the record's +0x40 and the vector (x, y, z) held on the stack, then copies the
// vector to +0x34 and stores 1000.0f at +0x4c.
// FUNCTION: GP4 0x0050a280
void __cdecl FUN_0050a280(Unknown_0050a280* record, uint32_t first, uint32_t x, uint32_t y, uint32_t z) {
    uint32_t vector[3];
    vector[1] = y;
    uint32_t* words = reinterpret_cast<uint32_t*>(record);
    for (int i = 0; i < 26; i++) {
        words[i] = 0;
    }
    record->Unknown00 = first;
    vector[0] = x;
    record->One04 = 0x3f800000;
    record->One08 = 0x3f800000;
    record->One0c = 0x3f800000;
    vector[2] = z;
    gp4::stdcall_<0x0055bad9, int32_t>(record->Result40, vector);
    record->Vector34[0] = x;
    record->Vector34[1] = y;
    record->Vector34[2] = z;
    record->Value4c = 0x447a0000;
}
GP4_IMPL(0x0050a280, FUN_0050a280, "cdecl(ptr[0x70]:bytes, i32, f32, f32, f32) -> void")
