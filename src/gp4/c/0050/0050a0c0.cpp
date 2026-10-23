#include <gp4/gp4.h>

typedef uint32_t(__stdcall* timeGetDevCaps_t)(void* caps, uint32_t size);
typedef uint32_t(__stdcall* timeBeginPeriod_t)(uint32_t period);
typedef uint32_t(__stdcall* timeSetEvent_t)(uint32_t delay, uint32_t resolution, uint32_t callback, uint32_t user,
                                            uint32_t flags);

struct TimeCaps_0050a0c0 { uint32_t PeriodMin; uint32_t PeriodMax; };

// Starts GP4's multimedia timer: when the period at 0x0066d710 lies within the device's supported range
// (timeGetDevCaps), begins that period and starts a periodic timeSetEvent (callback 0x0050a190, user value
// the window handle 0x00b1c7f0), keeping the timer id at 0x00b2ce60 and setting the running flag 0x00b2cf00
// when it started. Returns the running flag. An unsupported period shows GP4 message 0x897 (0x0054c20d) and
// returns 0.
// FUNCTION: GP4 0x0050a0c0
uint32_t __cdecl MMTimer_Start() {
    TimeCaps_0050a0c0 caps;
    GP4_IAT(timeGetDevCaps_t, 0x005f0374)(&caps, 8);
    uint32_t period = GP4_GLOBAL(uint32_t, 0x0066d710);
    if (period < caps.PeriodMin || period > caps.PeriodMax) {
        gp4::cdecl_<0x0054c20d, int>();
        return 0;
    }
    GP4_IAT(timeBeginPeriod_t, 0x005f0388)(period);
    uint32_t window = GP4_GLOBAL(uint32_t, 0x00b1c7f0);
    uint32_t delay = GP4_GLOBAL(uint32_t, 0x0066d710);
    uint32_t id = GP4_IAT(timeSetEvent_t, 0x005f0378)(delay, delay, 0x0050a190, window, 1);
    GP4_GLOBAL(uint32_t, 0x00b2ce60) = id;
    if (id != 0) {
        GP4_GLOBAL(uint8_t, 0x00b2cf00) = 1;
    }
    return GP4_GLOBAL(uint8_t, 0x00b2cf00);
}
GP4_IMPL(0x0050a0c0, MMTimer_Start,
         "cdecl() -> u32; globals=fuzz:i32; gfields={0x00b2cf00:u8{=0,1}}; emu=skip:win32 timeGetDevCaps+timeBeginPeriod+timeSetEvent")
