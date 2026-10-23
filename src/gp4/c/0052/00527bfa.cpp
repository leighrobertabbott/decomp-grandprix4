#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws [0x008174a0] text lines in a loop. Line i (1-based) is drawn with eax = 0x11b + 0x14 * (i - 1)
// (the y coordinate, stepping 0x14), ebx = 0xf1 and edx = i: the formatter 0x0054cbd1 runs, the line
// text is expanded into the buffer 0x00823100 (edi) from the index edx (eax = edx) by 0x0054dac1,
// then 0x0054d763, 0x0054d798, and the text (esi = 0x00823100) is drawn by 0x0054d708 and 0x0054d211.
// Each pass is a `pushal ... popal` pair: every register comes back, only the flags of the last
// callee remain; they are then replaced by `add eax, 0x14 ; inc edx ; dec ecx` (CF from the add).
// With a zero count only `or ecx, ecx` has run. On exit ecx = 0, ebx = 0xf1 (when the loop ran).
// FUNCTION: GP4 0x00527bfa
void __cdecl FUN_00527bfa(gp4::Regs* r) {
    uint32_t count = GP4_GLOBAL(uint32_t, 0x008174a0);
    uint32_t flags = gp4::flags::merge(r->eflags, gp4::flags::logic32(count));
    if (count == 0u) {
        r->ecx = 0u;
        r->eflags = flags;
        return;
    }

    uint32_t eax = 0x0000011bu;
    uint32_t edx = 1u;
    do {
        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.eax = eax;
        c.ebx = 0x000000f1u;
        c.ecx = count;
        c.edx = edx;
        c.eflags = flags;
        gp4::call_regs(0x0054cbd1, c);
        c.edi = 0x00823100u;
        c.eax = c.edx;
        gp4::call_regs(0x0054dac1, c);
        gp4::call_regs(0x0054d763, c);
        gp4::call_regs(0x0054d798, c);
        c.esi = 0x00823100u;
        gp4::call_regs(0x0054d708, c);
        gp4::call_regs(0x0054d211, c);
        // popal: registers back; the flags stay those of the last callee
        flags = c.eflags;

        flags = gp4::flags::merge(flags, gp4::flags::add32(eax, 0x14u));
        eax += 0x14u;
        flags = gp4::flags::merge(flags, gp4::flags::inc32(edx, flags));
        ++edx;
        flags = gp4::flags::merge(flags, gp4::flags::dec32(count, flags));
        --count;
    } while (count != 0u);

    r->eax = eax;
    r->ebx = 0x000000f1u;
    r->ecx = 0u;
    r->edx = edx;
    r->eflags = flags;
}
GP4_IMPL(0x00527bfa, FUN_00527bfa, "regs(eax:u32, ebx:u32, edx:u32) -> (eax, ebx, ecx, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x008174a0:u32[0..3], 0x0083595e*3/4:ptr[64]:u8{=0,0x20,0x41,0x42}}")
