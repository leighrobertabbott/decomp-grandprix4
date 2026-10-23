#include <gp4/gp4.h>
#include <gp4/flags.h>

namespace F = gp4::flags;

static inline void setFlags(gp4::Regs& c, uint32_t arith) {
    c.eflags = F::merge(c.eflags, arith);
}

// The "nearest row to 15000/6000" selection and the phase byte reset shared by the early-out paths.
static void selectDefault(gp4::Regs& c) {
    gp4::call_regs(0x0052109b, c);
    GP4_GLOBAL(uint8_t, 0x00852d9c) = 2u;
}

// Chooses what to restore from the elapsed time d = [0x00679b08] - [0x0066d814] (signed) of a replay
// segment, in two phases:
//   [0x00852d8c] != 0 and phase [0x00852d9c] == 1 with [0x0066d814] != 0:
//       d <= 0x3200:  0x0052109b;  d <= 0xd610:  0x005210c0;  otherwise 0x00520be3, 0x00525270 and
//       0x00510309(1); the phase byte [0x00852d9c] then becomes 2.
//   [0x00852d8c] == 0, or phase 1 without a start time: 0x0052109b, phase [0x00852d9c] = 2.
//   [0x00852d8c] != 0 and phase [0x00852d9c] != 1, with the second phase byte [0x00852d9b] == 1:
//       d >= 0xf230: 0x005210c0; d >= 0x4e20: 0x0052109b (phase [0x00852d9b] = 2); else the byte
//       [0x00852da4] = 0xff and [0x00852d9b] = 0.
// eax holds the last difference computed, the flags are those of the last compare or callee.
// FUNCTION: GP4 0x00520e71
void __cdecl FUN_00520e71(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t armed = GP4_GLOBAL(uint8_t, 0x00852d8c);
    setFlags(c, F::logic8(armed));
    if (armed != 0u) {
        const uint8_t phase = GP4_GLOBAL(uint8_t, 0x00852d9c);
        setFlags(c, F::sub8(phase, 1u));
        if (phase == 1u) {
            const uint32_t start = GP4_GLOBAL(uint32_t, 0x0066d814);
            setFlags(c, F::logic32(start));
            if (start != 0u) {
                uint32_t now = GP4_GLOBAL(uint32_t, 0x00679b08);
                c.eax = now - GP4_GLOBAL(uint32_t, 0x0066d814);
                setFlags(c, F::sub32(now, GP4_GLOBAL(uint32_t, 0x0066d814)));
                setFlags(c, F::sub32(c.eax, 0x3200u));
                if (static_cast<int32_t>(c.eax) > 0x3200) {
                    now = GP4_GLOBAL(uint32_t, 0x00679b08);
                    c.eax = now - GP4_GLOBAL(uint32_t, 0x0066d814);
                    setFlags(c, F::sub32(now, GP4_GLOBAL(uint32_t, 0x0066d814)));
                    setFlags(c, F::sub32(c.eax, 0xd610u));
                    if (static_cast<int32_t>(c.eax) > 0xd610) {
                        gp4::call_regs(0x00520be3, c);
                        gp4::call_regs(0x00525270, c);
                        c.eax = 1u;
                        gp4::call_regs(0x00510309, c);
                    } else {
                        gp4::call_regs(0x005210c0, c);
                    }
                    GP4_GLOBAL(uint8_t, 0x00852d9c) = 2u;
                    *r = c;
                    return;
                }
            }
        } else {
            const uint8_t second = GP4_GLOBAL(uint8_t, 0x00852d9b);
            setFlags(c, F::sub8(second, 1u));
            if (second == 1u) {
                const uint32_t now = GP4_GLOBAL(uint32_t, 0x00679b08);
                c.eax = now - GP4_GLOBAL(uint32_t, 0x0066d814);
                setFlags(c, F::sub32(now, GP4_GLOBAL(uint32_t, 0x0066d814)));
                setFlags(c, F::sub32(c.eax, 0xf230u));
                if (static_cast<int32_t>(c.eax) >= 0xf230) {
                    gp4::call_regs(0x005210c0, c);
                    GP4_GLOBAL(uint8_t, 0x00852d9b) = 2u;
                } else {
                    setFlags(c, F::sub32(c.eax, 0x4e20u));
                    if (static_cast<int32_t>(c.eax) >= 0x4e20) {
                        gp4::call_regs(0x0052109b, c);
                        GP4_GLOBAL(uint8_t, 0x00852d9b) = 2u;
                    } else {
                        GP4_GLOBAL(uint8_t, 0x00852da4) = 0xffu;
                        GP4_GLOBAL(uint8_t, 0x00852d9b) = 0u;
                    }
                }
            }
            *r = c;
            return;
        }
    }
    selectDefault(c);
    *r = c;
}
GP4_IMPL(0x00520e71, FUN_00520e71, "regs(eax:u32, edi:u32) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slot_00520b1b+copy_0063b814+links_0066fef0+ptrs_0066d818+ring_008943a0+records_008943a0+segw_00441e25+words_008943a0+ptr_0086850c+idx_00520b65+idx_00520be3; gfields={0x007a8e18:ptr[0x24000]:bytes, 0x007a8e1c:u32[1..8], 0x007c2e82:u8{=0,1}, 0x00852d8c:u8{=0,1,1,1}, 0x00852d9c:u8{=1,1,2}, 0x00852d9b:u8{=1,1,0,2}, 0x0066d814:u32{=0,1000,5000,5000}, 0x00679b08:u32{=0,2000,10000,20000,30000,60000,70000,100000}}")
