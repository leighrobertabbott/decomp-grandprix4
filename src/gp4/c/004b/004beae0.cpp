#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004beae0 {
    uint8_t Unknown00[8];
    int32_t Field08;
    int32_t Field0c;
    int32_t Field10;
    uint32_t Slot14;
    uint32_t Slot18;
    uint32_t Slot1c;
    uint32_t Slot20;
    uint8_t Unknown24[0xd5c];
    int32_t Override0d80;
};
#pragma pack(pop)

// Stores the two arguments at +0xc / +8 and the four driver-slot values the helpers 0x005167d4, 0x00516697,
// 0x005166ae and 0x005167ab leave in 0x00a6987c at +0x14..+0x20; +0x10 takes the value at +0xd80, or the
// first argument when that is the 99999 sentinel. (The compiler keeps the dead store of 0x10 to +8 for
// arguments above 0x11.)
// FUNCTION: GP4 0x004beae0
void __fastcall FUN_004beae0(Unknown_004beae0* self, void* /*edx*/, int32_t first, int32_t second) {
    if (second > 0x11) {
        self->Field08 = 0x10;
    }
    self->Field08 = second;
    self->Field0c = first;
    gp4::Regs c = {};
    gp4::call_regs(0x005167d4, c);
    self->Slot14 = GP4_GLOBAL(uint32_t, 0x00a6987c);
    gp4::call_regs(0x00516697, c);
    self->Slot18 = GP4_GLOBAL(uint32_t, 0x00a6987c);
    gp4::call_regs(0x005166ae, c);
    self->Slot1c = GP4_GLOBAL(uint32_t, 0x00a6987c);
    gp4::call_regs(0x005167ab, c);
    int32_t override = self->Override0d80;
    self->Slot20 = GP4_GLOBAL(uint32_t, 0x00a6987c);
    self->Field10 = override;
    if (override == 99999) {
        self->Field10 = self->Field0c;
    }
}
GP4_IMPL(0x004beae0, FUN_004beae0,
         "thiscall(ptr[0xe00]:{0xd80:i32{=99999,0,5}}, i32, i32{=-1,0,1,0x10,0x11,0x12,0x20}) -> void; globals=fuzz:i32+layout=order_00675958+keys_006759c8")
