#include <gp4/gp4.h>
#include <gp4/flags.h>

// Kept out of line: MSVC otherwise merges the two calls into one call with a selected address, hiding
// the callees from the shape audit.
static __declspec(noinline) void run_00524ce7(gp4::Regs& c) { gp4::call_regs(0x00524ce7, c); }
static __declspec(noinline) void run_00524dc7(gp4::Regs& c) { gp4::call_regs(0x00524dc7, c); }

// Loads the mode byte [0x0066d7a4] into cl; mode 0 or 0xc0 runs 0x00524ce7, any other mode 0x00524dc7
// (which takes the mode in cl). Registers and flags come back as the callee leaves them.
// FUNCTION: GP4 0x00524ef2
void __cdecl FUN_00524ef2(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x0066d7a4);
    c.ecx = (c.ecx & 0xffffff00u) | mode;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xc0u));
    if (mode == 0u || mode == 0xc0u) {
        run_00524ce7(c);
    } else {
        run_00524dc7(c);
    }
    *r = c;
}
GP4_IMPL(0x00524ef2, FUN_00524ef2, "regs(ecx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=ptr_00679d30+ptrtab_00524fa4+ptrs_006f2f6c+ring_00525205+pos_00525073+state_0044334d+mode_00526020; gfields={0x0066d7a4:u8{=0,0xc0,1,0x20,0x80}}; wall=1800")
