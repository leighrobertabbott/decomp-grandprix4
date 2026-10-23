#include <gp4/gp4.h>
#include <gp4/flags.h>

// `push edx ; call 0x00538e95 ; pop edx ; cmp edx, 2 ; jne ; call 0x00530022 ; call 0x005012f0 ;
// mov edx, 0 ; ret`: runs the menu value handler, then for command 2 also rebinds the static menu items
// to the render-state record (0x00530022) and runs the 0x005012f0 set-up. edx is cleared; the flags
// are those of `cmp edx, 2` or of the last callee. Twin of 0x005301ff / 0x0053021b.
// FUNCTION: GP4 0x00530237
void __cdecl FUN_00530237(gp4::Regs* r) {
    const uint32_t command = r->edx;
    gp4::call_regs(0x00538e95, *r);
    r->edx = command;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(command, 2u));
    if (command == 2u) {
        gp4::call_regs(0x00530022, *r);
        gp4::call_regs(0x005012f0, *r);
    }
    r->edx = 0u;
}
GP4_IMPL(0x00530237, FUN_00530237, "regs(eax:u32, edx:u32{1,2,5,6,0,1,2}, ebx:ptr[8]:u8{0,0,0,1,2}, esi:ptr[0x40]:u8{0,0,0,1,1,2,3,0x80}) -> (eax, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=sel_00531859+rsrec_007ad638+flag_008270d7")
