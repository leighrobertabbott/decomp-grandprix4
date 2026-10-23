#include <gp4/gp4.h>
#include <gp4/dinput8.h>

#pragma pack(push, 1)
// Force-feedback effect slot (0x28-byte records at 0x00ae68b8).
struct Unknown_005069d0_Slot {
    IDirectInputEffect* Effect00;
    uint8_t Unknown04[0x24];
};
#pragma pack(pop)

// Updates force-feedback effect `slot`: without its effect object or with force feedback off (byte
// 0x007a8e0c) nothing happens. Otherwise the slot's kind [0x00ae6acc + 4*slot] goes to 0x00ae6988;
// kind 1 stores 0 in 0x00ae69b4 and scales `raw`, any other kind stores `raw` there and scales
// `value`; the scaled value (x * 3 / 2, clamped to +-10000) goes to 0x00ae6af4, `param` to 0x00ae69b8,
// and the DIEFFECT 0x00ae696c is applied with SetParameters(DIEP_DIRECTION | DIEP_TYPESPECIFICPARAMS
// | DIEP_START). Returns the HRESULT (on the early exits the leftover eax: slot * 5, its low byte
// replaced by the flag byte).
// FUNCTION: GP4 0x005069d0
int __stdcall FF_SetEffect(int slot, int value, int raw, int param) {
    const int scaled_slot = slot * 5;
    IDirectInputEffect* effect = GP4_ARRAY(Unknown_005069d0_Slot, 0x00ae68b8)[slot].Effect00;
    if (effect == nullptr)
        return scaled_slot;
    const uint8_t enabled = GP4_GLOBAL(uint8_t, 0x007a8e0c);
    if (enabled == 0)
        return (scaled_slot & ~0xff) | enabled;

    const int kind = GP4_ARRAY(int32_t, 0x00ae6acc)[slot];
    GP4_GLOBAL(int32_t, 0x00ae6988) = kind;
    int magnitude = value * 3 / 2;
    if (kind == 1) {
        GP4_GLOBAL(int32_t, 0x00ae69b4) = 0;
        magnitude = raw * 3 / 2;
    } else {
        GP4_GLOBAL(int32_t, 0x00ae69b4) = raw;
    }
    if (magnitude > 10000)
        magnitude = 10000;
    else if (magnitude < -10000)
        magnitude = -10000;
    GP4_GLOBAL(int32_t, 0x00ae6af4) = magnitude;
    GP4_GLOBAL(int32_t, 0x00ae69b8) = param;
    return effect->SetParameters(GP4_ARRAY(uint8_t, 0x00ae696c), 0x20000140u);
}
GP4_IMPL(0x005069d0, FF_SetEffect, "stdcall(u32{=0,1}, i32{0,1,-1,6666,-6666,6667,-6667,7000,-7000,2147483647,-2147483648}, i32{0,1,-1,6666,-6666,6667,-6667,7000,-7000,2147483647,-2147483648}, i32) -> i32; globals=layout=fx_005069d0")
