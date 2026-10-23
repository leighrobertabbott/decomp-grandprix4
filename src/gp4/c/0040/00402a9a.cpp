#include <gp4/gp4.h>
#include <gp4/x87.h>

// FUNCTION: GP4 0x00402a9a
// Converts the three angle doubles at 0x00622c98 / 0x00622ca0 / 0x00622ca8 to 32-bit angle units
// (multiplied by the 2^31/pi scale at 0x006f2be4) and stores them at 0x00622bd0 / 4 / 8. Hand-written
// callers read edx after the call, so this is a regs routine that leaves every register alone.
void __cdecl FUN_00402a9a(gp4::Regs* /*r*/) {
    GP4_GLOBAL(int32_t, 0x00622bd0) = gp4::x87::fistp32(gp4::x87::ext(GP4_GLOBAL(double, 0x00622c98)) * gp4::x87::ext(GP4_GLOBAL(double, 0x006f2be4)));
    GP4_GLOBAL(int32_t, 0x00622bd4) = gp4::x87::fistp32(gp4::x87::ext(GP4_GLOBAL(double, 0x00622ca0)) * gp4::x87::ext(GP4_GLOBAL(double, 0x006f2be4)));
    GP4_GLOBAL(int32_t, 0x00622bd8) = gp4::x87::fistp32(gp4::x87::ext(GP4_GLOBAL(double, 0x00622ca8)) * gp4::x87::ext(GP4_GLOBAL(double, 0x006f2be4)));
}
GP4_IMPL(0x00402a9a, FUN_00402a9a, "regs() -> (); globals=fuzz:f64")
