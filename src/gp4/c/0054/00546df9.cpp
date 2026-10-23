#include <gp4/gp4.h>
#include <gp4/flags.h>

// Formats the time value in eax into a text buffer. While [0x008222ec] is not 0xff, or the dword
// [0x00822280] is zero, the time is formatted into the shared buffer by 0x0052ad47. Otherwise, when
// eax - [0x00831a3d] is not negative, a '+' (0x2b) is written at edi, edi advances and the
// time is formatted after it by 0x0052ad57 with ebp = 0; a negative difference writes nothing. eax
// keeps the difference on that path; the flags are those of the last flag writer executed.
// FUNCTION: GP4 0x00546df9
void __cdecl FUN_00546df9(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x008222ec);
    uint32_t arith = gp4::flags::sub8(mode, 0xffu);
    bool useDefault = (mode != 0xffu);
    if (!useDefault) {
        const uint32_t enabled = GP4_GLOBAL(uint32_t, 0x00822280);
        arith = gp4::flags::sub32(enabled, 0u);
        useDefault = (enabled == 0u);
    }
    c.eflags = gp4::flags::merge(c.eflags, arith);

    if (useDefault) {
        gp4::call_regs(0x0052ad47, c);
    } else {
        const uint32_t limit = GP4_GLOBAL(uint32_t, 0x00831a3d);
        arith = gp4::flags::sub32(c.eax, limit);
        c.eax -= limit;
        c.eflags = gp4::flags::merge(c.eflags, arith);
        const bool less = ((arith & gp4::flags::SF) != 0u) != ((arith & gp4::flags::OF) != 0u);
        if (!less) {
            *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi)) = 0x2bu;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.edi, c.eflags));
            c.edi += 1u;
            c.ebp = 0u;
            gp4::call_regs(0x0052ad57, c);
        }
    }
    *r = c;
}
GP4_IMPL(0x00546df9, FUN_00546df9, "regs(eax:u32, edi:ptr[0x100]:bytes, ebp:u32) -> (eax, ebp, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+script_0052ad37; gfields={0x008222ec:u8{=0xff,0,1}, 0x00822280:u32{=0,1}}")
