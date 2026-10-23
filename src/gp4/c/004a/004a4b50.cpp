#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Target_004a4b50 {
    uint8_t Unknown00[4];
    int32_t Key04;
};
struct Slot_004a4b50 {
    uint8_t Active00;
    uint8_t Unknown01[3];
    Target_004a4b50* Target04;
};
struct Unknown_004a4b50 {
    uint8_t Unknown00[0x1c];
    Slot_004a4b50 Slots1c[22];
};
#pragma pack(pop)

// Looks through the 22 eight-byte slots at +0x1c for an active one (byte +0) whose target (dword +4) has the
// given key at +4. Only al carries the answer (1 found, 0 not found); the upper 24 bits of eax keep the
// address of the slot's target field that was reached (one past the last slot when nothing matched).
// FUNCTION: GP4 0x004a4b50
uint32_t __fastcall FUN_004a4b50(Unknown_004a4b50* self, void* /*edx*/, int32_t key) {
    int32_t i = 0;
    do {
        const Slot_004a4b50* slot = &self->Slots1c[i];
        if (slot->Active00 != 0 && slot->Target04->Key04 == key) {
            return (reinterpret_cast<uint32_t>(&slot->Target04) & 0xffffff00u) | 1u;
        }
        ++i;
    } while (i < 22);
    return reinterpret_cast<uint32_t>(&self->Slots1c[22].Target04) & 0xffffff00u;
}
GP4_IMPL(0x004a4b50, FUN_004a4b50, "thiscall(ptr[0xe0]:{0x1c*22/8:u8{=0,1}, 0x20*22/8:ptr[0x10]:{4:i32{=1,2,3}}}, i32{=1,2,3,4}) -> u32")
