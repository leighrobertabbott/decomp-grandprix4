#include <gp4/gp4.h>
#include <gp4/x87.h>

#pragma pack(push, 1)
struct Unknown_004de9c0 {
    uint8_t Unknown00[0x28];
    float M28;
    float M2c;
    float M30;
    uint8_t Unknown34[0x14];
    float M48;
    float M4c;
    float M50;
    uint8_t Unknown54[0x14];
    float M68;
    float M6c;
    float M70;
    uint8_t Unknown74[0x8c];
};
#pragma pack(pop)

// Transforms two 2D points (x1, y1) and (x2, y2) by the 2x2 basis stored at +0x28/+0x30 (first axis)
// and +0x48/+0x50 (second axis), each sum kept at extended precision before its float store; the
// first result also gets the translation +0x68/+0x70 added. The first stack argument is not used.
// The original also loads and tests the byte behind the pointer at 0x00a539bc without branching on it
// (the load is kept by passing the byte through an opaque x87 helper).
// FUNCTION: GP4 0x004de9c0
void __fastcall FUN_004de9c0(Unknown_004de9c0* self, void* /*edx*/, int /*unused*/, float x1, float y1,
                             float x2, float y2, float* out1, float* out2) {
    using namespace gp4::x87;
    ext_i32(*GP4_GLOBAL(const uint8_t*, 0x00a539bc));
    out1[0] = narrow_f32(ext_f32(y1) * ext_f32(self->M48) + ext_f32(x1) * ext_f32(self->M28));
    out1[1] = narrow_f32(ext_f32(y1) * ext_f32(self->M50) + ext_f32(x1) * ext_f32(self->M30));
    out2[0] = narrow_f32(ext_f32(y2) * ext_f32(self->M48) + ext_f32(x2) * ext_f32(self->M28));
    out2[1] = narrow_f32(ext_f32(y2) * ext_f32(self->M50) + ext_f32(x2) * ext_f32(self->M30));
    out1[0] = narrow_f32(ext_f32(self->M68) + ext_f32(out1[0]));
    out1[1] = narrow_f32(ext_f32(self->M70) + ext_f32(out1[1]));
}
GP4_IMPL(0x004de9c0, FUN_004de9c0, "thiscall(ptr[0x100]:{0x28:f32, 0x30:f32, 0x48:f32, 0x50:f32, 0x68:f32, 0x70:f32}, i32, f32, f32, f32, f32, ptr[8]:f32, ptr[8]:f32) -> void; gfields={0x00a539bc:ptr[16]:bytes}")
