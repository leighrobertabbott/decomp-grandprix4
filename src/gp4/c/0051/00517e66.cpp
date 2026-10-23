#include <gp4/gp4.h>
#include <gp4/flags.h>

// Overlay refresh gate: when [0x0066d814] <= 0x5b00 (signed) and [0x0066d844] is nonzero, the byte
// [0x0088ff46] is set to 0xff, the overlay group is redrawn by 0x00517d36 and [0x006f3b7c] becomes 0xff;
// otherwise [0x0088ff46] is cleared. No register changes. The flags are those of the last compare on the
// skipped paths and those 0x00517d36 leaves after the redraw.
// FUNCTION: GP4 0x00517e66
void __cdecl FUN_00517e66(gp4::Regs* r) {
    const int32_t limit = GP4_GLOBAL(int32_t, 0x0066d814);
    uint32_t arith = gp4::flags::sub32(static_cast<uint32_t>(limit), 0x5b00u);
    if (limit <= 0x5b00) {
        const uint32_t enabled = GP4_GLOBAL(uint32_t, 0x0066d844);
        arith = gp4::flags::sub32(enabled, 0u);
        if (enabled != 0u) {
            GP4_GLOBAL(uint8_t, 0x0088ff46) = 0xffu;
            gp4::Regs c = *r;
            c.st_in = 0;
            c.st_out = 0;
            c.eflags = gp4::flags::merge(c.eflags, arith);
            gp4::call_regs(0x00517d36, c);
            GP4_GLOBAL(uint8_t, 0x006f3b7c) = 0xffu;
            r->eflags = gp4::flags::merge(r->eflags, c.eflags);
            return;
        }
    }
    GP4_GLOBAL(uint8_t, 0x0088ff46) = 0u;
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x00517e66, FUN_00517e66, "regs() -> (cf, pf, af, zf, sf, of); globals=layout=gfx_0051d1df; gfields={0x0066d88d:u8{=0,1,2,3,16}, 0x0066d814:i32{=0,0x5b00,0x5b01,-1,100,50000}, 0x0066d844:u32{=0,1,5}}")
