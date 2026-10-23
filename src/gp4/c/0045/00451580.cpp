#include <gp4/gp4.h>
#include <gp4/x87.h>

// Runs the CRT float-to-int routine 0x005daabc on an extended value kept on the x87 stack.
static inline int32_t FloatToInt(const gp4::x87::Ext& value) {
    gp4::Regs c = {};
    c.st_in = 1;
    gp4::x87::set_in_st(c, 0, value);
    gp4::call_regs(0x005daabc, c);
    return static_cast<int32_t>(c.eax);
}

// Packs three floats (scaled by the constant at 0x005f050c plus the bias at 0x005f0508) and a fourth float scaled by
// 0x005f0510 into one dword: d + ((a - (b << 8)) << 8 + c) << 8, with a, c, d from the three floats in order and b from
// the second argument.
// FUNCTION: GP4 0x00451580
int32_t __stdcall FUN_00451580(const float* values, float extra) {
    using namespace gp4::x87;
    uint32_t a = static_cast<uint32_t>(FloatToInt(ext_f32(values[0]) * ext_f32(GP4_GLOBAL(float, 0x005f050c)) + ext_f32(GP4_GLOBAL(float, 0x005f0508))));
    uint32_t b = static_cast<uint32_t>(FloatToInt(ext_f32(extra) * ext_f32(GP4_GLOBAL(float, 0x005f0510))));
    a = (a - (b << 8)) << 8;
    uint32_t c = static_cast<uint32_t>(FloatToInt(ext_f32(values[1]) * ext_f32(GP4_GLOBAL(float, 0x005f050c)) + ext_f32(GP4_GLOBAL(float, 0x005f0508))));
    a = (a + c) << 8;
    uint32_t d = static_cast<uint32_t>(FloatToInt(ext_f32(values[2]) * ext_f32(GP4_GLOBAL(float, 0x005f050c)) + ext_f32(GP4_GLOBAL(float, 0x005f0508))));
    return static_cast<int32_t>(d + a);
}
GP4_IMPL(0x00451580, FUN_00451580, "stdcall(ptr[0x10]:{0:f32, 4:f32, 8:f32}, f32) -> i32")
