#include <gp4/gp4.h>

// Refreshes the multiplayer front-end state of the current player id [0x00ae6ca4]: 0x0053efad with
// ebx = 0x923, then 0x00541a70 and 0x00541a3a with eax = the id again, then 0x00541c1f and 0x00541b03.
// Registers and flags thread through the callees.
// FUNCTION: GP4 0x005407f7
void __cdecl FUN_005407f7(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = GP4_GLOBAL(uint32_t, 0x00ae6ca4);
    c.ebx = 0x923u;
    gp4::call_regs(0x0053efad, c);
    c.eax = GP4_GLOBAL(uint32_t, 0x00ae6ca4);
    gp4::call_regs(0x00541a70, c);
    c.eax = GP4_GLOBAL(uint32_t, 0x00ae6ca4);
    gp4::call_regs(0x00541a3a, c);
    gp4::call_regs(0x00541c1f, c);
    gp4::call_regs(0x00541b03, c);
    *r = c;
}
GP4_IMPL(0x005407f7, FUN_005407f7, "regs(ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a+host_00b1bb40+qpc_0054e733+items_0054d7c0+script_all_00835846; gfields={0x00b1b8f0*22/0x1c:u32{=0,1,2,2,3,0xffffffff,0x80000000,0x7fffffff}, 0x00b1b8dc*22/0x1c:u32{=0x41414141,0x61616161,0x20202020,0x30303030,0x00424344}, 0x00b1b8e0*22/0x1c:u32{=0x41414141,0x61616161,0x20202020,0x30303030,0x00424344}, 0x00b1b8e4*22/0x1c:u32{=0x41414141,0x61616161,0x20202020,0x30303030,0x00424344}, 0x00b1b8e8*22/0x1c:u32{=0}}")
