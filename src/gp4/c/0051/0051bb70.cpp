#include <gp4/gp4.h>
#include <gp4/flags.h>

// Builds the three-word records of the table at 0x007c535c from the run list at 0x007c49fc (pushal/popal wrapper:
// every register comes back as it was at the pushal, i.e. eax = [0x00933a00], the others as passed in; the flags are
// those of the final `or al, al` that saw the end marker).
// Each run entry is 4 bytes {count, factor, first record, samples}; an entry with count 0 is {0, k}: the output
// pointer moves to record k of the table (6 bytes each) and the list advances by 2 bytes; {0, 0} ends the list.
// For every one of `count` outputs the interpolator 0x0051baa8 runs for `samples` consecutive source records
// (starting at `first record` and continuing across the outputs) with the factor in [0x00933a0c] and the three
// results are averaged: word 0 with a signed divide of the sum of the (sign-extended) first words, words 1 and 2
// with unsigned divides of the sums of the second and third words, each by `samples`. The divisor and the target
// of the interpolator are copied from [0x00933a6c] and the low word of [0x00933a00] first.
// FUNCTION: GP4 0x0051bb70
void __cdecl FUN_0051bb70(gp4::Regs* r) {
    GP4_GLOBAL(uint32_t, 0x00933a70) = GP4_GLOBAL(uint32_t, 0x00933a6c);
    const uint32_t target = GP4_GLOBAL(uint32_t, 0x00933a00);
    GP4_GLOBAL(uint16_t, 0x00933a0a) = static_cast<uint16_t>(target);

    const uint8_t* entry = GP4_ARRAY(const uint8_t, 0x007c49fc);
    uint16_t* out = reinterpret_cast<uint16_t*>(static_cast<uintptr_t>(r->edi));

    for (;;) {
        const uint32_t count = entry[0];
        if (count == 0u) {
            const uint32_t slot = entry[1];
            if (slot == 0u) {
                break;
            }
            out = GP4_ARRAY(uint16_t, 0x007c535c) + slot * 3u;
            entry += 2;
            continue;
        }

        GP4_GLOBAL(uint16_t, 0x00933a0c) = entry[1];
        GP4_GLOBAL(uint16_t, 0x00933a62) = static_cast<uint16_t>(entry[2] - 1u);
        const uint32_t samples = entry[3];

        uint32_t remaining = count;
        do {
            GP4_GLOBAL(uint16_t, 0x00933a62) = static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x00933a62) + 1u);
            gp4::Regs call = {};
            gp4::call_regs(0x0051baa8, call);
            GP4_GLOBAL(int32_t, 0x00933a34) = static_cast<int32_t>(GP4_GLOBAL(int16_t, 0x00933a1a));
            GP4_GLOBAL(uint32_t, 0x00933a38) = GP4_GLOBAL(uint16_t, 0x00933a1c);
            GP4_GLOBAL(uint32_t, 0x00933a3c) = GP4_GLOBAL(uint16_t, 0x00933a1e);

            if (static_cast<int32_t>(samples) - 1 > 0) {
                uint32_t more = samples - 1u;
                do {
                    GP4_GLOBAL(uint16_t, 0x00933a62) = static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x00933a62) + 1u);
                    gp4::call_regs(0x0051baa8, call);
                    GP4_GLOBAL(int32_t, 0x00933a34) += static_cast<int32_t>(GP4_GLOBAL(int16_t, 0x00933a1a));
                    GP4_GLOBAL(uint32_t, 0x00933a38) += GP4_GLOBAL(uint16_t, 0x00933a1c);
                    GP4_GLOBAL(uint32_t, 0x00933a3c) += GP4_GLOBAL(uint16_t, 0x00933a1e);
                    --more;
                } while (more != 0u);
            }

            out[0] = static_cast<uint16_t>(GP4_GLOBAL(int32_t, 0x00933a34) / static_cast<int32_t>(samples));
            out[1] = static_cast<uint16_t>(GP4_GLOBAL(uint32_t, 0x00933a38) / samples);
            out[2] = static_cast<uint16_t>(GP4_GLOBAL(uint32_t, 0x00933a3c) / samples);
            out += 3;
            --remaining;
        } while (remaining != 0u);
        entry += 4;
    }

    r->eax = target;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(0u));
}
GP4_IMPL(0x0051bb70, FUN_0051bb70, "regs(edi:ptr[0x800]:bytes) -> (eax, cf, pf, af, zf, sf, of); gfields={0x00933a6c:i32{=0x100,0x200,0x1000,0x4000,0x10000,-0x100,-0x4000}, 0x00933a00:u32, 0x007c49fc:u8{=0}, 0x007c49fd:u8{=1,2,3}, 0x007c49fe:u8{=1,2,3}, 0x007c49ff:u8{=0,1,0x40,0x80,0xff}, 0x007c4a00:u8{=0,1,2,3,7}, 0x007c4a01:u8{=1,2,3,4}, 0x007c4a02:u8{=1,2}, 0x007c4a03:u8{=0,0x40,0xff}, 0x007c4a04:u8{=0,3,5}, 0x007c4a05:u8{=1,2,5}, 0x007c4a06:u8{=0}, 0x007c4a07:u8{=0}}")
