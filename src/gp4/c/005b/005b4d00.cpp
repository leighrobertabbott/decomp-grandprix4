#include <gp4/gp4.h>
#include <gp4/flags.h>

// When the object pointer at 0x00b2dd0c is set, forwards the argument (also in eax, as the original loads
// it) to 0x005b7900 on that object; ecx holds the pointer on the way in. A caller reads eax afterwards:
// the caller's own eax when the pointer is null, else what 0x005b7900 leaves.
// FUNCTION: GP4 0x005b4d00
void __cdecl FUN_005b4d00(gp4::Regs* r, void* arg0) {
    void* object = GP4_GLOBAL(void*, 0x00b2dd0c);
    r->ecx = (uint32_t)(uintptr_t)object;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(r->ecx));
    if (object != nullptr) {
        gp4::Regs c = *r;
        c.eax = (uint32_t)(uintptr_t)arg0;
        const uint32_t args[1] = {(uint32_t)(uintptr_t)arg0};
        gp4::call_regs_stdcall(0x005b7900, c, args);
        r->eax = c.eax;
        r->ecx = c.ecx;
        r->edx = c.edx;
        r->eflags = c.eflags;
    }
}
GP4_IMPL(0x005b4d00, FUN_005b4d00, "regs(eax:u32, arg0:ptr[0x1c]:bytes) -> (eax); gfields={0x00b2dd0c:nptr[0x2800]:{0x2710:nptr[0x20]:bytes, 0x2768:u32}}; emu=skip:win32 WaitForSingleObject+ReleaseMutex")
