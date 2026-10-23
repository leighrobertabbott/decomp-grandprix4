#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal ; pushal ; push [0x00833cc9] ; push [0x00833cc5] ; push esi ; call 0x004fd820 (stdcall, three
// arguments: the text at esi and the two counters) ; inc dword [0x00833cc5] ; popal ; popal. Every
// register is restored; the flags are those of the `inc dword` (CF kept from the callee).
// FUNCTION: GP4 0x0054d211
void __cdecl FUN_0054d211(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint32_t args[3] = {r->esi, GP4_GLOBAL(uint32_t, 0x00833cc5), GP4_GLOBAL(uint32_t, 0x00833cc9)};
    gp4::call_regs_stdcall(0x004fd820, c, args);

    const uint32_t counter = GP4_GLOBAL(uint32_t, 0x00833cc5);
    GP4_GLOBAL(uint32_t, 0x00833cc5) = counter + 1u;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::inc32(counter, c.eflags));
}
GP4_IMPL(0x0054d211, FUN_0054d211, "regs(esi:ptr[0x40]:u8{0x20,0x41,0x42,0}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32")
