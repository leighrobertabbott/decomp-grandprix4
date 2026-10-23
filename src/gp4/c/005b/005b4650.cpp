#include <gp4/gp4.h>
#include <gp4/flags.h>

// NO MATCH v1: a caller reads eax after the call (the original leaves the caller's eax when the object
// pointer is null, else what FUN_005b6d20 leaves: the argument or the object). Target: regs routine with
// the stack argument.
//
// When the object pointer at 0x00b2dd0c is set, forwards the argument (also in eax, as the original loads
// it) to FUN_005b6d20; ecx holds the pointer on the way in.
// FUNCTION: GP4 0x005b4650
void __cdecl FUN_005b4650(gp4::Regs* r, int32_t arg0) {
    void* object = GP4_GLOBAL(void*, 0x00b2dd0c);
    r->ecx = (uint32_t)(uintptr_t)object;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(r->ecx));
    if (object != nullptr) {
        gp4::Regs c = *r;
        c.eax = (uint32_t)arg0;
        const uint32_t args[1] = {(uint32_t)arg0};
        gp4::call_regs_stdcall(0x005b6d20, c, args);
        r->eax = c.eax;
        r->ecx = c.ecx;
        r->edx = c.edx;
        r->eflags = c.eflags;
    }
}
GP4_IMPL(0x005b4650, FUN_005b4650, "regs(eax:u32, arg0:i32{=0,1,2,3}) -> (eax); gfields={0x00b2dd0c:nptr[0x58]:bytes, 0x00b3d52c*4/4:ptr[0x400]:{0x30:i32{=0xf,0,1}, 0x3c4:i32{=0}}}")
