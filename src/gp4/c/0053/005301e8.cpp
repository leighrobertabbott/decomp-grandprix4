#include <gp4/gp4.h>
#include <gp4/flags.h>

// `push edx ; call 0x00538e95 ; pop edx ; cmp edx, 2 ; jne ; call 0x0052fe95 ; mov edx, 0 ; ret`:
// runs the menu value handler, then for command 2 also runs the memory/texture options set-up
// (0x0052fe95, a pushal wrapper). edx is cleared; the flags are those of `cmp edx, 2` or of the
// closing compare inside 0x0052fe95. Twin of 0x00530253 and 0x005327f7.
// FUNCTION: GP4 0x005301e8
void __cdecl FUN_005301e8(gp4::Regs* r) {
    const uint32_t command = r->edx;
    gp4::call_regs(0x00538e95, *r);
    r->edx = command;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(command, 2u));
    if (command == 2u) {
        gp4::call_regs(0x0052fe95, *r);
    }
    r->edx = 0u;
}
GP4_IMPL(0x005301e8, FUN_005301e8, "regs(eax:u32, edx:u32{1,2,5,6,0,1,2}, ebx:ptr[8]:u8{0,0,0,1,2}, esi:ptr[0x40]:u8{0,0,0,1,1,2,3,0x80}) -> (eax, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=dev_0053106d+cb_00531648+bits_007ad844+menu_0052fe95")
