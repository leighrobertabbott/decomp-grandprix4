#include <gp4/gp4.h>
#include <gp4/flags.h>

// Allocates eax bytes from the block pool with 0x005389b9. When that fails (CF set) the screen surface is
// cleared to colour 0 (0x00549d26) and the screen runner 0x0053c8c8 is run with esi = the descriptor
// 0x0082fcbc, inside a pushal/popal pair; every register comes back as 0x005389b9 left it, the flags are
// the runner's with CF forced on (stc). On success the registers and flags are the allocator's.
// FUNCTION: GP4 0x00538a77
void __cdecl FUN_00538a77(gp4::Regs* r) {
    gp4::call_regs(0x005389b9, *r);
    if ((r->eflags & static_cast<uint32_t>(gp4::CF)) == 0u) {
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = 0u;
    gp4::call_regs(0x00549d26, c);
    c.esi = 0x0082fcbcu;
    gp4::call_regs(0x0053c8c8, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags | static_cast<uint32_t>(gp4::CF));
}
GP4_IMPL(0x00538a77, FUN_00538a77, "regs(eax:u32{0,1,0x10,0x20,0x3f,0x40,0x41,0x80,0xc0,0x100,0x140,0x180,0x200,0x280,0x300,0xa06100,0xa06200,0xa06301,0xffffffff,0x1000000}) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=pool_005389b9+surfcopy_00549d55; gfields={0x00a562e9:u8{=0}, 0x0082fcc0:u32{=0,1,0xffffffff}, 0x0082fcc8:u32[0..7], 0x0082fccc:u32[0..7], 0x00835846*8/4:ptr[0x40]:u8{=0,0,0,0x11,0x20,0x41,0xff}}")
