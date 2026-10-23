#include <gp4/gp4.h>
#include <gp4/flags.h>

// Segment command-stream interpreter of the three track passes: the only caller 0x005560cc runs it with the
// pass byte [0x0086857c] = 1, 2 and 3, esi = the command words and edi = the first 0x160-byte segment record.
// Every word is stored in [0x00934dfc] (the running count the callees decrement):
//   0xffff          ends the stream (flags of `cmp word [0x934dfc], 0xffff`);
//   another negative word runs the handler ((word >> 8) & 0x7f) of the table 0x00556964 with cx =
//                   sar(word, 8) & 0xff7f and ebx = the target record: edi in pass 1, else
//                   edi + (word & 0xff) * 0x160, minus the ring size [0x00866ebc] at or past the end [0x00866eb8];
//   a count n >= 0  followed by four data words; [0x00852d20] = n, [0x00852ccc] = edi, then
//                   pass 1 decodes the data into the 0x8705xx block and builds n records with 0x0055b2bf,
//                   pass 2 interpolates (0x0055693b, only when [0x00852c38]), applies the command 0x00556d37
//                   and runs 0x00556cf1 for each of the n records,
//                   pass 3 runs 0x00556d1b for each of the n records.
namespace {

inline void CountDown(gp4::Regs& c, uint32_t routine) {
    for (;;) {
        const uint16_t left = GP4_GLOBAL(uint16_t, 0x00934dfc);
        const uint16_t next = static_cast<uint16_t>(left - 1u);
        GP4_GLOBAL(uint16_t, 0x00934dfc) = next;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(left, 1u));
        if (static_cast<int16_t>(next) < 0) {
            break;
        }
        gp4::call_regs(routine, c);
        c.edi += 0x160u;
    }
}

inline void DecodeSegment(gp4::Regs& c) {
    const uint32_t item = c.esi;

    uint32_t heading_step = static_cast<uint32_t>(GP4_FIELD(uint16_t, item, 0)) << 16;
    if (GP4_GLOBAL(uint8_t, 0x00852c38) != 0u) {
        heading_step |= GP4_GLOBAL(uint32_t, 0x00852c3c);
    }
    GP4_GLOBAL(uint32_t, 0x008705cc) = heading_step;

    uint32_t tilt_step = static_cast<uint32_t>(GP4_FIELD(uint16_t, item, 2)) << 16;
    if (GP4_GLOBAL(uint8_t, 0x00852c38) != 0u) {
        tilt_step |= GP4_GLOBAL(uint32_t, 0x00852c40);
    }
    GP4_GLOBAL(uint32_t, 0x008705d0) = tilt_step;

    GP4_GLOBAL(uint16_t, 0x008705c2) = 0u;
    const uint16_t previous = GP4_GLOBAL(uint16_t, 0x008705ec);
    GP4_GLOBAL(uint16_t, 0x008705ea) = previous;
    const uint16_t raw = GP4_FIELD(uint16_t, item, 4);
    GP4_GLOBAL(uint16_t, 0x008705b6) = raw;
    const uint16_t current = static_cast<uint16_t>((raw ^ 0x3000u) & 0xff37u);
    GP4_GLOBAL(uint16_t, 0x008705ec) = current;

    const uint16_t both = static_cast<uint16_t>(current & previous & 0x0c00u);
    c.ebx = (c.ebx & 0xffff0000u) | both;
    if (both != 0u && ((previous ^ current) & 4u) == 0u) {
        GP4_GLOBAL(uint16_t, 0x008705c2) = both;
    }

    const uint8_t kept = static_cast<uint8_t>(previous & 0x30u);
    GP4_GLOBAL(uint8_t, 0x008705c4) = kept;
    const uint8_t entering = static_cast<uint8_t>((current ^ 0x30u) & kept);
    GP4_GLOBAL(uint8_t, 0x008705c5) = entering;
    GP4_GLOBAL(uint16_t, 0x008705ac) = GP4_FIELD(uint16_t, item, 6);
    GP4_GLOBAL(uint32_t, 0x008705e4) = c.edi;

    c.eax = (tilt_step & 0xffff0000u) | (previous & 0xff00u) | kept;
    c.edx = (c.edx & 0xffff0000u) | (current & 0xff00u) | entering;
    c.esi = item + 8u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(item, 8u));
    gp4::call_regs(0x0055b2bf, c);
}

}  // namespace

// FUNCTION: GP4 0x00556b44
void __cdecl FUN_00556b44(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    for (;;) {
        const uint16_t word = GP4_FIELD(uint16_t, c.esi, 0);
        GP4_GLOBAL(uint16_t, 0x00934dfc) = word;
        c.esi += 2u;

        if (static_cast<int16_t>(word) < 0) {
            if (word == 0xffffu) {
                break;
            }
            const uint32_t high = static_cast<uint16_t>(static_cast<int16_t>(word) >> 8);
            const uint32_t index = high & 0x7fu;
            c.ecx = (c.ecx & 0xffff0000u) | (high & 0xff00u) | index;

            uint32_t record = c.edi;
            if (GP4_GLOBAL(uint8_t, 0x0086857c) != 1u) {
                record += static_cast<uint32_t>(word & 0xffu) * 0x160u;
                if (record >= GP4_GLOBAL(uint32_t, 0x00866eb8)) {
                    record -= GP4_GLOBAL(uint32_t, 0x00866ebc);
                }
            }
            c.ebx = record;

            const uint32_t offset = index << 2;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(offset, 0x00556964u));
            c.eax = *reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(offset + 0x00556964u));
            gp4::call_regs(c.eax, c);
            continue;
        }

        c.eax = word;
        GP4_GLOBAL(uint32_t, 0x00852d20) = word;
        GP4_GLOBAL(uint32_t, 0x00852ccc) = c.edi;

        const uint8_t pass = GP4_GLOBAL(uint8_t, 0x0086857c);
        if (pass == 1u) {
            DecodeSegment(c);
        } else if (pass == 2u) {
            const uint8_t interpolate = GP4_GLOBAL(uint8_t, 0x00852c38);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(interpolate, 0u));
            if (interpolate != 0u) {
                gp4::call_regs(0x0055693b, c);
            }
            gp4::call_regs(0x00556d37, c);
            CountDown(c, 0x00556cf1);
        } else {
            c.esi += 8u;
            CountDown(c, 0x00556d1b);
        }
    }

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(0xffffu, 0xffffu));
}
GP4_IMPL(0x00556b44, FUN_00556b44, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:ptr[0x20]:{0:u16{=0x8300,0x8301,0x8340,0x83ff,0x8400,0x84c5}, 2:u16{=1,2,3}, 4*4/2:u16, 12:u16{=1,2,3,0xffff}, 14*4/2:u16, 22:u16{=0xffff}}, edi:rec[0x8943a0,0x160,0..26]) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=seed_0062d1b4+nib_00870618+chan_0055ae63+mask_0055a082+multiply_0040ce7b+lerp_00556791+ring_008943a0+ring_0043d30c+bits_0055616f+flags2c_0055774b+ctr_00557f2e+rec2b_00556d1b+ptr_0086850c+hwm_00557f0e+masks_008705f4; gfields={0x0086857c:u8{=1,2,3}, 0x00852c38:u8{=0,1}, 0x00874b64:u8{0xff,0,1}, 0x00874b65:u8{0xff,0,1}}")
