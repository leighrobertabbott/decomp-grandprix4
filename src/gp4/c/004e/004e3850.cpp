#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Item_004e3850 {
    int32_t Kind00;
    uint32_t Value04;
    uint32_t Value08;
    uint32_t Value0c;
    uint32_t Value10;
    uint8_t Unknown14[0x24 - 0x14];
};
struct Unknown_004e3850 {
    uint8_t Unknown00[0x10];
    int32_t Count10;
    Item_004e3850* Items14;
    uint8_t Enabled18;
    uint8_t Unknown19[3];
    uint32_t Value1c;
    uint32_t Value20;
    uint32_t Value24;
    uint32_t Value28;
};
#pragma pack(pop)

// Copies parameter dwords into the object: when the byte at +0x18 is set, dwords 0..3 of `params` go to +0x1c..+0x28;
// then every item (0x24 bytes each, Count10 of them from Items14) whose kind is 3 or 10 receives dwords 4..7 of
// `params` at its +4..+0x10. The routine pops 8 dwords (`ret 0x20`) but only the first two are used; always returns 0.
// FUNCTION: GP4 0x004e3850
int32_t __stdcall FUN_004e3850(Unknown_004e3850* self, const uint32_t* params, int32_t /*unused2*/, int32_t /*unused3*/,
                               int32_t /*unused4*/, int32_t /*unused5*/, int32_t /*unused6*/, int32_t /*unused7*/) {
    if (self->Enabled18 != 0) {
        self->Value1c = params[0];
        self->Value20 = params[1];
        self->Value24 = params[2];
        self->Value28 = params[3];
    }
    for (int32_t i = 0; i < self->Count10; i++) {
        const int32_t kind = self->Items14[i].Kind00;
        if (kind == 3 || kind == 10) {
            self->Items14[i].Value04 = params[4];
            self->Items14[i].Value08 = params[5];
            self->Items14[i].Value0c = params[6];
            self->Items14[i].Value10 = params[7];
        }
    }
    return 0;
}
GP4_IMPL(0x004e3850, FUN_004e3850, "stdcall(ptr[0x40]:{0x10:i32{=-1,0,1,2,3,4}, 0x14:ptr[0xa0]:{0*4/0x24:i32{=3,10,1,5}}, 0x18:u8{=0,1}}, ptr[0x20]:bytes, i32, i32, i32, i32, i32, i32) -> i32")
