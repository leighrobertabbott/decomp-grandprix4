#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_0045c180 {
    uint8_t Unknown00[0x14];
    float Vec14[3];
};
#pragma pack(pop)

static inline float absf(float x) { return x < 0.0f ? -x : x; }

// Calls the D3DX thunk at 0x0055bdef (stdcall: out vector, the argument, the data at this+0x14) and returns 0
// when any component of the resulting 3-float vector exceeds the limit float at 0x005f0428 in magnitude,
// otherwise 1 (a NaN component is not "greater", so it passes).
// FUNCTION: GP4 0x0045c180
uint8_t __fastcall FUN_0045c180(Unknown_0045c180* self, void* /*edx*/, float* arg) {
    float out[3];
    gp4::stdcall_<0x0055bdef, float*>(out, arg, self->Vec14);
    if (absf(out[0]) > GP4_GLOBAL(float, 0x005f0428)) return 0;
    if (absf(out[1]) > GP4_GLOBAL(float, 0x005f0428)) return 0;
    if (absf(out[2]) > GP4_GLOBAL(float, 0x005f0428)) return 0;
    return 1;
}
GP4_IMPL(0x0045c180, FUN_0045c180, "thiscall(ptr[0x60]:f32, ptr[0x40]:f32) -> u8")
