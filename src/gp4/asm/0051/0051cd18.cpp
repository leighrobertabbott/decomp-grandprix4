#include <gp4/gp4.h>
#include <gp4/flags.h>

// Selects the data set of a track for the loader (esi = the name pointer, stored in [0x00a69878]). Inside a
// pushal/popal pair it stores the driver value of 0x0051bf99 in [0x00a6987c], the byte [0x00937de0] (2 when the
// byte [0x007c2ea9] is zero) in [0x00a69880] and runs 0x004aa170. When the byte [0x007ad869] is set the name is
// handed to the loader 0x004a8520 (pushal/popal around it, [0x00a69878] = esi again, result stored in [0x00a6fe64]);
// a zero result returns with the carry set and the flags of that compare. Otherwise (or when the loader cleared
// the byte) the track index [0x007ad894] is stored in [0x00a69878] and 0x004aa530 runs. The routine returns with
// the carry clear; every register comes back unchanged and only the flags of the last writer remain.
// FUNCTION: GP4 0x0051cd18
void __cdecl FUN_0051cd18(gp4::Regs* r) {
    GP4_GLOBAL(uint32_t, 0x00a69878) = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0051bf99, c);
    GP4_GLOBAL(uint32_t, 0x00a6987c) = c.eax;

    uint32_t mode = GP4_GLOBAL(uint8_t, 0x00937de0);
    const uint8_t classic = GP4_GLOBAL(uint8_t, 0x007c2ea9);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(classic, 0u));
    if (classic == 0u) {
        mode = 2u;
    }
    GP4_GLOBAL(uint32_t, 0x00a69880) = mode;
    c.eax = mode;
    gp4::call_regs(0x004aa170, c);
    uint32_t arith = c.eflags;

    const uint8_t loadFlag = GP4_GLOBAL(uint8_t, 0x007ad869);
    arith = gp4::flags::sub8(loadFlag, 0u);
    if (loadFlag != 0u) {
        GP4_GLOBAL(uint32_t, 0x00a69878) = GP4_GLOBAL(uint32_t, 0x007ad894);
        GP4_GLOBAL(uint32_t, 0x00a69878) = r->esi;

        gp4::Regs t = *r;
        t.st_in = 0;
        t.st_out = 0;
        t.st_xin_mask = 0;
        t.st_xout_mask = 0;
        t.eflags = gp4::flags::merge(t.eflags, arith);
        gp4::call_regs(0x004a8520, t);
        GP4_GLOBAL(uint32_t, 0x00a6fe64) = t.eax;
        arith = gp4::flags::sub32(t.eax, 0u);
        if (t.eax == 0u) {
            r->eflags = gp4::flags::merge(r->eflags, (arith & ~1u) | 1u);
            return;
        }
    }

    const uint8_t again = GP4_GLOBAL(uint8_t, 0x007ad869);
    arith = gp4::flags::sub8(again, 0u);
    if (again == 0u) {
        gp4::Regs t = *r;
        t.st_in = 0;
        t.st_out = 0;
        t.st_xin_mask = 0;
        t.st_xout_mask = 0;
        t.eflags = gp4::flags::merge(t.eflags, arith);
        t.eax = GP4_GLOBAL(uint32_t, 0x007ad894);
        GP4_GLOBAL(uint32_t, 0x00a69878) = t.eax;
        gp4::call_regs(0x004aa530, t);
        arith = t.eflags;
    }

    r->eflags = gp4::flags::merge(r->eflags, arith & ~1u);
}
GP4_IMPL(0x0051cd18, FUN_0051cd18, "regs(esi:ptr[0x80]:{0:u32{=0x64697267,0x41414141,0x656d6167,0x656d6167,0x665f6376}, 4:u32{=0x656e696c,0x7466656c,0x41414141,0x736d616a,0x736d616a,0x61726572}, 8:u32{=0}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=drv22_0052d402+trk_007ad894; gfields={0x007ad869:u8{=0,0,1}, 0x007c2ea9:u8{=0,1}}")
