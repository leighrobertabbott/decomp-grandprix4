#include <gp4/gp4.h>
#include <gp4/flags.h>

// Driver-option menu value handler: runs the generic item handler 0x00538e95 (command in edx), then dispatches on
// the command again: 2 rebuilds the cursor items with 0x0052d20d, 5 and 6 clear the dword [0x0082fd88]. edx
// comes back 0. The flags are those of the last compare on the path (`cmp edx, 2`, `cmp edx, 5`, `cmp edx, 6`) or
// of the callee 0x0052d20d.
// FUNCTION: GP4 0x0052d1e0
void __cdecl FUN_0052d1e0(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    const uint32_t command = c.edx;
    gp4::call_regs(0x00538e95, c);
    c.edx = command;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(command, 2u));
    if (command == 2u) {
        gp4::call_regs(0x0052d20d, c);
    } else {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(command, 5u));
        bool clear = command == 5u;
        if (!clear) {
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(command, 6u));
            clear = command == 6u;
        }
        if (clear) {
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        }
    }
    c.edx = 0u;
    *r = c;
}
GP4_IMPL(0x0052d1e0, FUN_0052d1e0, "regs(eax:u32, ebx:ptr[8]:u8{0,0,0,1,2}, ecx:u32, edx:u32{1,2,5,6,0,1,2}, esi:ptr[0x40]:u8{0,0,0,1,1,2,3,0x80}, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=keys_0052848b+frames_008174f8+mode_007aafd3+flag_007ab020+cell_0053ae38+menu_0052d57f; gfields={0x0082fd5e:u8{=0}, 0x007ab1a0:u8{0xff,0,1}, 0x00823690:u32[0..21], 0x007c2a48*44/1:u8, 0x007c2a74*44/1:u8{0,1,1,1,2}}")
