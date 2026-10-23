#include <gp4/gp4.h>
#include <gp4/flags.h>

// `push edx ; call 0x00538fe7 ; pop edx ; cmp edx, 2 ; jne ; call 0x00530022 ; call 0x005012f0 ;
// mov edx, 0 ; ret`: runs the menu value handler, then for command 2 also the menu set-up 0x00530022 and
// 0x005012f0 (which reads the configuration with GetPrivateProfileStringA). edx is cleared. The flags are
// those of `cmp edx, 2`, or after command 2 those of the compiled 0x005012f0, whose last flag writer is
// its closing `add esp, 0x40` (they depend on the stack address, so no flag output is declared).
// Twin of 0x0053021b and 0x00530237 (cf. 0x005301e8).
// FUNCTION: GP4 0x005301ff
void __cdecl FUN_005301ff(gp4::Regs* r) {
    const uint32_t command = r->edx;
    gp4::call_regs(0x00538fe7, *r);
    r->edx = command;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(command, 2u));
    if (command == 2u) {
        gp4::call_regs(0x00530022, *r);
        gp4::call_regs(0x005012f0, *r);
    }
    r->edx = 0u;
}
GP4_IMPL(0x005301ff, FUN_005301ff, "regs(eax:u32, edx:u32{1,2,5,6,0,1,2}, ebx:ptr[0x40]:u8{0,0,0,1,2}, esi:ptr[0x40]:u8{0,0,0,1,1,2,3,0x80}) -> (eax, ebx, ecx, edx, esi, edi, ebp); globals=fuzz:i32+layout=sel_00531859+rsrec_007ad638+flag_008270d7; wall=1800; emu=skip:win32 GetPrivateProfileStringA")
