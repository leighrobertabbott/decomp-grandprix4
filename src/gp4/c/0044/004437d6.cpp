#include <gp4/gp4.h>

static inline uint32_t parity8(uint32_t value) {
    uint32_t p = value & 0xffu;
    p ^= p >> 4;
    p ^= p >> 2;
    p ^= p >> 1;
    return (p & 1u) == 0u ? 0x04u : 0u;
}

// Flags of `test byte, 0xff`: CF = OF = AF = 0.
static inline uint32_t testFlags8(uint32_t value) {
    const uint32_t result = value & 0xffu;
    return parity8(result) | (result == 0u ? 0x40u : 0u) | ((result & 0x80u) != 0u ? 0x80u : 0u);
}

// Flags of the 8-bit `add left, right`.
static inline uint32_t addFlags8(uint32_t left, uint32_t right) {
    const uint32_t result = (left + right) & 0xffu;
    return ((left + right) > 0xffu ? 0x01u : 0u)
        | parity8(result)
        | (((left ^ right ^ result) & 0x10u) != 0u ? 0x10u : 0u)
        | (result == 0u ? 0x40u : 0u)
        | ((result & 0x80u) != 0u ? 0x80u : 0u)
        | ((~(left ^ right) & (left ^ result) & 0x80u) != 0u ? 0x800u : 0u);
}

static inline void setFlags(gp4::Regs& c, uint32_t flags) {
    c.eflags = (c.eflags & ~0x8d5u) | flags;
}

// Per-frame update of the car-state tables. Runs the (empty) 0x004437d5, 0x00441eb8 and 0x004437af, then branches
// on the sign of the mode byte [0x007c2ea9]: non-negative runs 0x00442988, 0x004431cf and 0x00443996; negative
// runs 0x004425e0, 0x00443abb and 0x004438f8, then adds 2 to the byte counter [0x0066d8ac] (0x0043b689 on carry)
// and, when [0x0066d87f] is set, 0x20 to [0x0066d8ae] (0x00442018 on carry). One register block is threaded
// through every call; the flags are those of the last flag writer (a callee, the `test` or an `add`).
// FUNCTION: GP4 0x004437d6
void __cdecl FUN_004437d6(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    gp4::call_regs(0x004437d5, c);
    gp4::call_regs(0x00441eb8, c);
    gp4::call_regs(0x004437af, c);

    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007c2ea9);
    setFlags(c, testFlags8(mode));
    if ((mode & 0x80u) == 0u) {
        gp4::call_regs(0x00442988, c);
        gp4::call_regs(0x004431cf, c);
        gp4::call_regs(0x00443996, c);
    } else {
        gp4::call_regs(0x004425e0, c);
        gp4::call_regs(0x00443abb, c);
        gp4::call_regs(0x004438f8, c);

        const uint32_t counter = GP4_GLOBAL(uint8_t, 0x0066d8ac);
        GP4_GLOBAL(uint8_t, 0x0066d8ac) = static_cast<uint8_t>(counter + 2u);
        setFlags(c, addFlags8(counter, 2u));
        if (counter + 2u > 0xffu) {
            gp4::call_regs(0x0043b689, c);
        }

        const uint32_t enabled = GP4_GLOBAL(uint8_t, 0x0066d87f);
        setFlags(c, testFlags8(enabled));
        if (enabled != 0u) {
            const uint32_t phase = GP4_GLOBAL(uint8_t, 0x0066d8ae);
            GP4_GLOBAL(uint8_t, 0x0066d8ae) = static_cast<uint8_t>(phase + 0x20u);
            setFlags(c, addFlags8(phase, 0x20u));
            if (phase + 0x20u > 0xffu) {
                gp4::call_regs(0x00442018, c);
            }
        }
    }

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = (r->eflags & ~0x8d5u) | (c.eflags & 0x8d5u);
}
GP4_IMPL(0x004437d6, FUN_004437d6, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); cases=600; globals=fuzz:i32+layout=cars_0066fef0+carcc_0043a785+ring_008943a0+records_008943a0+segw_00441e25+state_00441eb8+trackgeo_008943a0+tbl_00868598+state_0041104f+flag_007a97a0+list_0066fe3c+state_00412af5+state_00403800+state_0040f629+lanes_0040da62+pend_0040daeb+ranges_004322a6+state_0040705f+frac_0040705f+state_00406b0a+ring_00406ac7+bounds_00406a57+ring_00405a12+links_00405a12+pit_00406dbb+state_0040759e+trackfar_008943a0+segflag_004381ab+ctl_007ab548+carst_0040f6d0+carf_00410d04+counter_0040f0dd+counts_0066ec49+state_004059ef+state_004094e3+div_00403bb6+trk_007ad894+circ_007adb50+lvl_007adb86+codes_0043ba12+curves_0062ecb0+wheel_00410a1c+state_0066d8c0+words_0062d210+state_0042595c+carno_0066ff6c+state_0040f112+gain_00408790+state_004087aa+div_0060138c+state_0040860a+state_00405f77+levels_006f2cc4+tbl_0066d94c+state_0043c1ba+state_0043c31b+state_0043ca8b+state_0043c4d9+tabs_0043ced2+state_00411109+scale_0066ec60+keys_00408c3e+state_00431ffb+start_004098fd+car_00442baa+state_0040fa01+lap_0043b482+clock_0066d814+list_00443278+order_00675958+stream_0062d1a0+state_00443996+flags_00408f7b+cars_004436f9+cars_0044303b+state_0043b920+flags_0066d909+keys_0044329f+gate_004431cf+cars_00433d8d+flags_00432dcf+state_00432f18+state_004320f2+words_008943a0+ptr_0086850c+geom_008943a0+state_0044334d+state_0040eb6b+state_0040d8a5+ctl_007ab590+carx_0042fe2f+cars_00443648+gap_0043530b+scan_00409aec+view_00a4df50+dw_00532d48+state_0043260e+state_00442d1f+cur_0066d81c+state_00413f28+full_00518b09+chan_005188f5+chan_00518654+snd_00518758+sndsel_00518545+idx_0051efa6+state_0040e949+state_0040dfe9; gfields={0x007c2ea9:u8{=0,0x7f,0x80,0xff}, 0x0066d8ac:u8{=0,0xfd,0xfe,0xff,1}, 0x0066d8ae:u8{=0,0xdf,0xe0,0xff}, 0x0066d87f:u8{=0,1}, 0x0066d898:i16{=0,0,1,2,3,4,5,6,7,7,8,9,-1}, 0x0066d83c:u32{=0,1,0x7fffffff,0x80000000,0xffffffff}, 0x0066d8aa:u8{=0,1,0x80}, 0x0066d820:u32{=0,0x66fef0,0x67030c,0x670728}, 0x007aafd4:u8{=0,1}, 0x0088f63a:u8{=0,1}, 0x00866e8c:u16{=0,1,2}, 0x0066d896:u8{=0x81,0x81,0x80,0}, 0x007c2e6c:u8{=0,0,0,1}, 0x00868558:u16[1..0xffff], 0x0066d88c:u8{=1,2,3,4,5,6,1,2,3,4,5,6,0,7,0xff}, 0x0066d844:u32{0,0,100,1000,30000,65536,0x80000000,0x7fffffff}, 0x0066d88d:u8{=0,1,2,3,4,4,4,5,6,0x7f,0xff}, 0x00852d6a:u8{0,0,1}, 0x007ad868:u8{0,1}, 0x007ab185:u8{0xff,0,1}, 0x00b1cc68:u32{0,1,0x12345678}, 0x0088f6f0:i32, 0x0088fc20:i32}")
