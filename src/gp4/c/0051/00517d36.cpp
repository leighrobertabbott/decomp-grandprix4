#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the 2-D overlay element group 0x1c (element record 0x19, frame 0, record 0) through the gate
// 0x0051d1d0, then repeats group 0x1d (element record 0x1a, record = frame) for the frames
// [0x66d88d] - 1 down to 0. pushal/popal around the whole routine and around every call restore
// every register (edi is loaded from [0x874ee4] once and passed to each call), so only the flags
// survive: those of the last call, then `test edx, -1` of the count, then the `dec edx` of the last
// loop step (CF kept) when the count is nonzero.
// FUNCTION: GP4 0x00517d36
void __cdecl FUN_00517d36(gp4::Regs* r) {
    const uint32_t buffer = GP4_GLOBAL(uint32_t, 0x00874ee4);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.edi = buffer;
    c.ebx = 0x19u;
    c.ebp = 0x1cu;
    c.eax = 0u;
    c.edx = 0u;
    gp4::call_regs(0x0051d1d0, c);
    uint32_t eflags = c.eflags;

    const uint32_t count = GP4_GLOBAL(uint8_t, 0x0066d88d);
    eflags = gp4::flags::merge(eflags, gp4::flags::logic32(count));
    if (count != 0u) {
        uint32_t frame = count - 1u;
        eflags = gp4::flags::merge(eflags, gp4::flags::dec32(count, eflags));
        for (;;) {
            gp4::Regs d = *r;
            d.st_in = 0;
            d.st_out = 0;
            d.eflags = eflags;
            d.edi = buffer;
            d.ebx = 0x1au;
            d.ebp = 0x1du;
            d.eax = frame;
            d.edx = frame;
            gp4::call_regs(0x0051d1d0, d);
            eflags = d.eflags;

            const uint32_t next = frame - 1u;
            eflags = gp4::flags::merge(eflags, gp4::flags::dec32(frame, eflags));
            frame = next;
            if (static_cast<int32_t>(next) < 0) {
                break;
            }
        }
    }
    r->eflags = gp4::flags::merge(r->eflags, eflags);
}
GP4_IMPL(0x00517d36, FUN_00517d36, "regs() -> (cf, pf, af, zf, sf, of); globals=layout=gfx_0051d1df; gfields={0x0066d88d:u8{=0,1,2,3,16}}")
