#include <gp4/gp4.h>
#include <gp4/flags.h>

// `pushal ; ...; popal ; ret` gate: when the mode byte [0x0066d7a4] is zero it clamps eax & 0xf to 3 and
// calls the overlay element gate 0x0051d1d0 with eax = frame, ebx = 3, ebp = 6, edx = 0, the flags being
// those of `cmp eax, 3`. popal restores every general register, so only the flags survive: those of
// `test byte [0x66d7a4], 0xff` when the byte is nonzero, otherwise the callee's. The spec pins the
// renderer switch [0x007ad869] to 0 (software path): with it set, the callee chain ends in the compiled
// renderer 0x004a96a0 whose last flag writer is stack-pointer arithmetic (PF/AF follow the stack address,
// which differs between the original and the reconstruction); no caller reads these flags.
// FUNCTION: GP4 0x005146b3
void __cdecl FUN_005146b3(gp4::Regs* r) {
    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x0066d7a4);
    if (mode != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(mode));
        return;
    }
    uint32_t frame = r->eax & 0xfu;
    const uint32_t compared = gp4::flags::sub32(frame, 3u);
    if (static_cast<int32_t>(frame) > 3) {
        frame = 3u;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = frame;
    c.ebx = 3u;
    c.ebp = 6u;
    c.edx = 0u;
    c.eflags = gp4::flags::merge(c.eflags, compared);
    gp4::call_regs(0x0051d1d0, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x005146b3, FUN_005146b3, "regs(eax:u32) -> (cf, pf, af, zf, sf, of); globals=layout=gfx_0051d1df; gfields={0x0066d7a4:u8{=0,1}, 0x007ad869:u8{=0}}")
