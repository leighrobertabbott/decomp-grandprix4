#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005adc30 {
    uint8_t Unknown00[0x36];
    uint16_t Count36;
    uint8_t Unknown38[0x23c];
    uint8_t Flag274;
    uint8_t Unknown275[3];
    int32_t* Table278;
    uint8_t Unknown27c[8];
    int32_t Selected284;
};
#pragma pack(pop)

// When the flag at +0x274 is set, scans the Count36 dwords of the table at +0x278 for the first
// non-zero entry and stores it at +0x284 (returning 0); with no entry it clears +0x284.
// Returns 1 when the flag is clear or nothing was found.
// FUNCTION: GP4 0x005adc30
int32_t __fastcall FUN_005adc30(Unknown_005adc30* self) {
    if (self->Flag274 != 0) {
        int32_t count = self->Count36;
        int32_t i = 0;
        if (count > 0) {
            const int32_t* p = self->Table278;
            do {
                if (*p != 0) {
                    self->Selected284 = self->Table278[i];
                    return 0;
                }
                i++;
                p++;
            } while (i < count);
        }
        self->Selected284 = 0;
    }
    return 1;
}
GP4_IMPL(0x005adc30, FUN_005adc30, "thiscall(ptr[0x290]:{0x36:u16[0..5], 0x274:u8{=0,1,2}, 0x278:ptr[0x40]:i32{=0,0,0,1,5}}) -> i32")
