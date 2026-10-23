#include <gp4/gp4.h>
#include <gp4/flags.h>

// Command loop: mirrors the word [0x007c2e70] into [0x0088f633], asks the dispatcher 0x00531f9c for
// command 0x35 and branches on its result (values above 2 count as 2, the jump table at 0x512150):
// 0 runs the session body 0x00512187 (a pushal wrapper) and puts the word [0x007c2e70] back as it was
// before the call, 1 runs 0x00512fe0 (through the thunk 0x0051217f), and both go round again; anything
// else returns with eax = 0x512158 (8 + the table base) and the flags of that `add`.
// FUNCTION: GP4 0x00512124
void __cdecl FUN_00512124(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    for (;;) {
        GP4_GLOBAL(uint16_t, 0x0088f633) = GP4_GLOBAL(uint16_t, 0x007c2e70);
        c.eax = (c.eax & 0xffff0000u) | 0x35u;
        gp4::call_regs(0x00531f9c, c);

        uint32_t choice = c.eax;
        if (choice >= 3u) {
            choice = 2u;
        }
        const uint32_t slot = choice << 2;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(slot, 0x00512150u));
        c.eax = slot + 0x00512150u;
        if (choice == 0u) {
            const uint16_t saved = GP4_GLOBAL(uint16_t, 0x007c2e70);
            gp4::call_regs(0x00512187, c);
            GP4_GLOBAL(uint16_t, 0x007c2e70) = saved;
        } else if (choice == 1u) {
            gp4::call_regs(0x00512fe0, c);
        } else {
            break;
        }
    }
    *r = c;
}
GP4_IMPL(0x00512124, FUN_00512124, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
