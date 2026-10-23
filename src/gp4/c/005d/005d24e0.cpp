#include <gp4/gp4.h>
#include <gp4/x87.h>
#include <gp4/flags.h>

// FUNCTION: GP4 0x005d24e0
void __cdecl FUN_005d24e0(gp4::Regs* r, uint32_t replace, float value, uint32_t copy) {
    auto* self = reinterpret_cast<uint8_t*>(r->ecx);
    uint32_t result = r->eax;
    if (static_cast<uint8_t>(replace)) {
        union { float f; uint32_t u; } bits;
        bits.f = value;
        result = bits.u;
        GP4_FIELD(uint32_t, self, 0x3a4) = result;
    } else {
        GP4_FIELD(float, self, 0x3a4) = gp4::x87::narrow_f32(
            gp4::x87::ext_f32(value) + gp4::x87::ext_f32(GP4_FIELD(float, self, 0x3a4)));
    }
    const uint8_t copy_byte = static_cast<uint8_t>(copy);
    r->eax = (result & 0xffffff00u) | copy_byte;
    if (copy_byte) {
        r->edx = GP4_FIELD(uint32_t, self, 0x3a4);
        GP4_FIELD(uint32_t, self, 0x3a8) = r->edx;
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(copy_byte));
}
GP4_IMPL(0x005d24e0, FUN_005d24e0, "regs(ecx:ptr[0x3b0]:f32, eax:u32, edx:u32, arg0:u32, arg1:f32, arg2:u32) -> (eax, edx); pop=12")
