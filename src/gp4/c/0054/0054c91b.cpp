#include <gp4/gp4.h>
#include <gp4/flags.h>

// When the dword [0x838bc8] is nonzero, runs the command dispatcher 0x00531f9c with command 0x75 and
// edx = [0x838bcc] (the dispatcher's eax/flags come back). edx holds the checked dword on every path;
// the flags are those of `or edx, edx` when it is zero, else those the dispatcher leaves.
// FUNCTION: GP4 0x0054c91b
void __cdecl FUN_0054c91b(gp4::Regs* r) {
    const uint32_t flag = GP4_GLOBAL(uint32_t, 0x00838bc8);
    const uint32_t arith = gp4::flags::logic32(flag);
    r->edx = flag;
    r->eflags = gp4::flags::merge(r->eflags, arith);
    if (flag == 0u) {
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.edx = GP4_GLOBAL(uint32_t, 0x00838bcc);
    c.eax = 0x75u;
    gp4::call_regs(0x00531f9c, c);
    *r = c;
}
GP4_IMPL(0x0054c91b, FUN_0054c91b, "regs() -> (eax, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00838bc8:u32{=0,1,0xffffffff}}")
