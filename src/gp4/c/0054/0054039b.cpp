#include <gp4/gp4.h>
#include <gp4/flags.h>

// Session notice (once): when more than one of the 22 session slots is used (0x005419ea counts them in eax) and the
// dword [0x0083000c] is still zero, the event 1 is sent with 0x005403ca (al = 1, ebx = edx = 0) and the dword becomes
// 4. Registers and flags come back as the last callee leaves them, or as `cmp eax, 1` / `cmp dword, 0` set them.
// FUNCTION: GP4 0x0054039b
void __cdecl FUN_0054039b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    gp4::call_regs(0x005419ea, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 1u));
    if (c.eax > 1u) {
        const uint32_t sent = GP4_GLOBAL(uint32_t, 0x0083000c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(sent, 0u));
        if (sent == 0u) {
            c.eax = (c.eax & 0xffffff00u) | 1u;
            c.ebx = 0u;
            c.edx = 0u;
            gp4::call_regs(0x005403ca, c);
            GP4_GLOBAL(uint32_t, 0x0083000c) = 4u;
        }
    }
    *r = c;
}
GP4_IMPL(0x0054039b, FUN_0054039b, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a; gfields={0x0083000c:u32{=0,0,4}, 0x00b1b8d8*22/0x1c:u32{=0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2}}")
