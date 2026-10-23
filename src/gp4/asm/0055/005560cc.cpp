#include <gp4/gp4.h>
#include <gp4/flags.h>

// Three-pass driver over the record window starting at edi. Stores edi in [0x00866ec0], runs 0x00555b85 and
// 0x00555bec, clears [0x0086854c] / [0x00868550] and sets the phase byte [0x0086857c] = 1, then runs
// 0x00556b44 with esi/edi saved on the stack. The window length (edi after 0x00556b44 minus [0x00866ec0]) goes to
// [0x00866ebc] and the end pointer to [0x00866eb8]; 0x00558d9b, 0x0055625e, 0x00556339 (and 0x00557d0c when the
// byte [0x00852c38] is set) follow. Phase 2: esi/edi are restored, 0x00556b44 and 0x00555c2a run, then 0x0055a01d
// (only when [0x00852c38] is clear) and 0x005589cb. Phase 3: esi/edi restored again, 0x00556b44, 0x00558e4c and
// 0x0055616f. One register block is threaded through every call; the flags are the last callee's (the
// `sub edi, [..]` and `cmp byte, 0` flags matter only to a callee that keeps part of them).
// FUNCTION: GP4 0x005560cc
void __cdecl FUN_005560cc(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    GP4_GLOBAL(uint32_t, 0x00866ec0) = c.edi;
    gp4::call_regs(0x00555b85, c);
    gp4::call_regs(0x00555bec, c);
    GP4_GLOBAL(uint32_t, 0x0086854c) = 0u;
    GP4_GLOBAL(uint32_t, 0x00868550) = 0u;
    GP4_GLOBAL(uint8_t, 0x0086857c) = 1u;

    const uint32_t savedEsi = c.esi;
    const uint32_t savedEdi = c.edi;
    gp4::call_regs(0x00556b44, c);
    GP4_GLOBAL(uint32_t, 0x00866eb8) = c.edi;
    const uint32_t start = GP4_GLOBAL(uint32_t, 0x00866ec0);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.edi, start));
    c.edi = c.edi - start;
    GP4_GLOBAL(uint32_t, 0x00866ebc) = c.edi;
    gp4::call_regs(0x00558d9b, c);
    gp4::call_regs(0x0055625e, c);
    gp4::call_regs(0x00556339, c);
    const uint32_t flag = GP4_GLOBAL(uint8_t, 0x00852c38);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(flag, 0u));
    if (flag != 0u) {
        gp4::call_regs(0x00557d0c, c);
    }
    GP4_GLOBAL(uint8_t, 0x0086857c) = 2u;
    c.edi = savedEdi;
    c.esi = savedEsi;

    gp4::call_regs(0x00556b44, c);
    gp4::call_regs(0x00555c2a, c);
    const uint32_t flag2 = GP4_GLOBAL(uint8_t, 0x00852c38);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(flag2, 0u));
    if (flag2 == 0u) {
        gp4::call_regs(0x0055a01d, c);
    }
    gp4::call_regs(0x005589cb, c);
    c.edi = savedEdi;
    c.esi = savedEsi;
    GP4_GLOBAL(uint8_t, 0x0086857c) = 3u;

    gp4::call_regs(0x00556b44, c);
    gp4::call_regs(0x00558e4c, c);
    gp4::call_regs(0x0055616f, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = (r->eflags & ~0x8d5u) | (c.eflags & 0x8d5u);
}
GP4_IMPL(0x005560cc, FUN_005560cc, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:ptr[0x30]:{0:u16{=1,2,3}, 2*4/2:u16, 10:u16{=0x8300,0x8301,0x8340,0x83ff,0x8400,0x84c5}, 12:u16{=1,2,3}, 14*4/2:u16, 22:u16{=1,2,3,0xffff}, 24*4/2:u16, 32:u16{=0xffff}}, edi:rec[0x8943a0,0x160,1..25]) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=seed_0062d1b4+nib_00870618+chan_0055ae63+mask_0055a082+multiply_0040ce7b+lerp_00556791+ring_008943a0+ring_0043d30c+bits_0055616f+flags2c_0055774b+ctr_00557f2e+rec2b_00556d1b+ptr_0086850c+hwm_00557f0e+masks_008705f4+segs_00558d9b+src_00558d9b+segflag_004381ab+walk_00557083+geo_005558c6+walk_00555c49+ring_00555b28+wave_005587a0+raise_005589cb+recs_00558e4c; gfields={0x00852c38:u8{=0,1}, 0x00874b64:u8{0xff,0,1}, 0x00874b65:u8{0xff,0,1}}; wall=3600")
