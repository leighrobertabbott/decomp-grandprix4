#include <gp4/gp4.h>
#include <gp4/flags.h>

// `pushal ; cmp [0x82fd34], 0x845192 ; jne skip ; mov byte [0x82fd5f], 0xff ; mov al, 0xff ;
// call 0x0053ee02 ; popal ; ret`: when the cursor dword 0x0082fd34 equals the table address 0x00845192 the
// byte 0x0082fd5f is raised; then 0x0053ee02 stores 0xff into the staging byte (when the gate byte
// 0x007a9794 is 0xff). popal restores every general register, so only the flags of the callee remain.
// FUNCTION: GP4 0x00537453
void __cdecl FUN_00537453(gp4::Regs* r) {
    const uint32_t cursor = GP4_GLOBAL(uint32_t, 0x0082fd34);
    const uint32_t arith = gp4::flags::sub32(cursor, 0x00845192u);
    if (cursor == 0x00845192u) {
        GP4_GLOBAL(uint8_t, 0x0082fd5f) = 0xff;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = (c.eax & 0xffffff00u) | 0xffu;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    gp4::call_regs(0x0053ee02, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00537453, FUN_00537453, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0082fd34:u32{=0x845192,0,1}, 0x007a9794:u8{=0xff,0xff,0}}")
