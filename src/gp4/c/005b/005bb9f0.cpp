#include <gp4/gp4.h>
#include <gp4/x87.h>

#pragma pack(push, 1)
struct Unknown_005bb9f0 {
    uint8_t Unknown00[4];
    float Value04;
    float Value08;
    float Value0c;
    uint8_t Unknown10[0xf0];
};
#pragma pack(pop)

// Reads the clock (0x005c0260, left on the x87 stack at full precision), adds the time since the previous reading
// (+4) to the accumulated time (+8), stores the new reading at +4 and returns whether the accumulated time has
// reached the limit at +0xc (false when unordered).
// FUNCTION: GP4 0x005bb9f0
uint8_t __fastcall FUN_005bb9f0(Unknown_005bb9f0* self, void* /*edx*/) {
    using namespace gp4::x87;
    gp4::Regs c = {};
    c.ecx = (uint32_t)self;
    gp4::call_regs(0x005c0260, c);
    const Ext now = out_st(c, 0);
    const Ext elapsed = now - ext_f32(self->Value04);
    self->Value08 = narrow_f32(elapsed + ext_f32(self->Value08));
    self->Value04 = narrow_f32(now);
    return self->Value08 >= self->Value0c;
}
GP4_IMPL(0x005bb9f0, FUN_005bb9f0, "thiscall(ptr[0x100]:{4:f32, 8:f32, 0xc:f32}) -> u8; emu=skip:win32 GetSystemTimeAsFileTime")
