#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a7c60 {
    uint8_t   Unknown00[4];
    uint16_t  Count04;
    uint16_t  Capacity06;
    uint32_t* Values08;
    uint16_t* Tags0c;
};
#pragma pack(pop)

// Packs the table: moves every nonzero dword of Values08[0..Capacity06) (with its word in Tags0c) down to the
// next free slot, zeroing the slot it came from, and counts them in Count04. Returns 0x3e9 when that count
// differs from the number of used slots reported by 0x005a7cf0 (low 16 bits compared), otherwise 0.
// FUNCTION: GP4 0x005a7c60
int32_t __fastcall FUN_005a7c60(Unknown_005a7c60* self, void* /*edx*/) {
    self->Count04 = 0;
    if (self->Capacity06 != 0) {
        uint16_t index = 0;
        do {
            const uint32_t value = self->Values08[index];
            if (value != 0) {
                self->Values08[self->Count04] = value;
                self->Tags0c[self->Count04] = self->Tags0c[index];
                if (index != self->Count04) {
                    self->Values08[index] = 0;
                    self->Tags0c[index] = 0;
                }
                self->Count04 = self->Count04 + 1;
            }
            index++;
        } while (index < self->Capacity06);
    }
    const uint16_t used = (uint16_t)gp4::thiscall_<0x005a7cf0, int32_t>(self);
    return (self->Count04 != used) ? 0x3e9 : 0;
}
GP4_IMPL(0x005a7c60, FUN_005a7c60, "thiscall(ptr[0x20]:{4:u16{=0,3}, 6:u16[0..8], 8:ptr[0x40]:u32{0,1,2,0xffffffff}, 0xc:ptr[0x20]:bytes}) -> i32")
