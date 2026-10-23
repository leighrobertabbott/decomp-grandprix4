#include <gp4/gp4.h>
#include <gp4/x87.h>

#pragma pack(push, 1)
struct Unknown_005ce1f0 {
    uint8_t Unknown00[0x84];
    float Left84;
    float Top88;
    float Width8c;
    float Height90;
    uint8_t Unknown94[0x20];
};
#pragma pack(pop)

// Point-in-rectangle test: true when x lies strictly between Left84 and Left84 + Width8c and y strictly
// between Top88 and Top88 + Height90. The sums stay at extended precision on the x87 stack; an
// unordered (NaN) comparison counts as "less" for the first test of each pair and as outside for the
// second.
// FUNCTION: GP4 0x005ce1f0
uint8_t __fastcall FUN_005ce1f0(const Unknown_005ce1f0* self, void* /*edx*/, float x, float y) {
    using namespace gp4::x87;
    if ((fcom(ext_f32(self->Left84), ext_f32(x)) & 0x0100) == 0) return 0;
    if ((fcom(ext_f32(self->Width8c) + ext_f32(self->Left84), ext_f32(x)) & 0x4100) != 0) return 0;
    if ((fcom(ext_f32(self->Top88), ext_f32(y)) & 0x0100) == 0) return 0;
    if ((fcom(ext_f32(self->Height90) + ext_f32(self->Top88), ext_f32(y)) & 0x4100) != 0) return 0;
    return 1;
}
GP4_IMPL(0x005ce1f0, FUN_005ce1f0, "thiscall(ptr[0xa8]:{0x84:f32[-4..4], 0x88:f32[-4..4], 0x8c:f32[0..4], 0x90:f32[0..4]}, f32[-4..4], f32[-4..4]) -> u8")
