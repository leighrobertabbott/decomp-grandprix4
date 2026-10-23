#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal/popal wrapper over the pit-lane window records of the 0x160-byte segment ring at 0x008943a0
// (dword +0x44 of a record links it to a record of the other lane, 0 = none). Every register comes
// back; the flags are those of the last `and dword [edi+0x2c], edx`.
//   - [0x00866ef0] = the first record from [0x00866f00] walking forward (+0x160, wrapped at the lap end
//     [0x00866ecc] / pit start [0x00891500] / pit end [0x00866ef8]) whose link is nonzero and >= [0x00866ed0];
//   - [0x00866ef4] = the first record from [0x00866f04], stepped back first (clamped at the pit start, else
//     wrapped by [0x00866ec4] below the lap start [0x00891504]), whose link is nonzero and <= [0x00866ed4];
//   - the flag words of the four window records [0x008684f0] (+0x2c), [0x00866ed0] (+0x2c - 0x160),
//     [0x00866ed4] (+0x2c) and [0x008684f4] (+0x2c - 0x160) are ORed into five words each (0x00559bab);
//   - for every record from 0x00894240 to the lap end whose link is nonzero: records below [0x00866f10]
//     with a link in [[0x00866ed4], [0x008684f4]] (kept in ecx) and records at or above it with a link in
//     [[0x008684f0], [0x00866ed0]] (kept in ebp) get word +0x48 |= 0x1000, dword +0x2c |= 0x80000000 and the
//     attribute merge 0x00559be4 (eax = the link, edi = the record);
//   - the top bit is cleared again in the last record kept in ecx and the last kept in ebp.
// FUNCTION: GP4 0x00559c37
static inline uint32_t StepForward(uint32_t record) {
    record += 0x160u;
    if (record >= GP4_GLOBAL(uint32_t, 0x00866ecc)) {
        if (record < GP4_GLOBAL(uint32_t, 0x00891500)) {
            record -= GP4_GLOBAL(uint32_t, 0x00866ec4);
        } else if (record >= GP4_GLOBAL(uint32_t, 0x00866ef8)) {
            record = GP4_GLOBAL(uint32_t, 0x00866ef8) - 0x160u;
        }
    }
    return record;
}

static inline uint32_t StepBack(uint32_t record) {
    if (record < GP4_GLOBAL(uint32_t, 0x00891500)) {
        record -= 0x160u;
        if (record < GP4_GLOBAL(uint32_t, 0x00891504)) {
            record += GP4_GLOBAL(uint32_t, 0x00866ec4);
        }
    } else {
        record -= 0x160u;
        if (record < GP4_GLOBAL(uint32_t, 0x00891500)) {
            record = GP4_GLOBAL(uint32_t, 0x00891500);
        }
    }
    return record;
}

void __cdecl FUN_00559c37(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    uint32_t record = GP4_GLOBAL(uint32_t, 0x00866f00);
    for (;;) {
        const uint32_t link = GP4_FIELD(uint32_t, record, 0x44);
        c.eax = link;
        if (link != 0u && link >= GP4_GLOBAL(uint32_t, 0x00866ed0)) {
            break;
        }
        record = StepForward(record);
    }
    GP4_GLOBAL(uint32_t, 0x00866ef0) = record;

    record = StepBack(GP4_GLOBAL(uint32_t, 0x00866f04));
    for (;;) {
        const uint32_t link = GP4_FIELD(uint32_t, record, 0x44);
        c.eax = link;
        if (link != 0u && link <= GP4_GLOBAL(uint32_t, 0x00866ed4)) {
            break;
        }
        record = StepBack(record);
    }
    GP4_GLOBAL(uint32_t, 0x00866ef4) = record;

    c.edi = GP4_GLOBAL(uint32_t, 0x008684f0);
    c.eax = (c.eax & 0xffff0000u) | GP4_FIELD(uint16_t, c.edi, 0x2c);
    gp4::call_regs(0x00559bab, c);
    c.edi = GP4_GLOBAL(uint32_t, 0x00866ed0);
    c.eax = (c.eax & 0xffff0000u) | GP4_FIELD(uint16_t, c.edi - 0x134u, 0);
    gp4::call_regs(0x00559bab, c);
    c.edi = GP4_GLOBAL(uint32_t, 0x00866ed4);
    c.eax = (c.eax & 0xffff0000u) | GP4_FIELD(uint16_t, c.edi, 0x2c);
    gp4::call_regs(0x00559bab, c);
    c.edi = GP4_GLOBAL(uint32_t, 0x008684f4);
    c.eax = (c.eax & 0xffff0000u) | GP4_FIELD(uint16_t, c.edi - 0x134u, 0);
    gp4::call_regs(0x00559bab, c);

    uint32_t low = c.ecx;
    uint32_t high = 0xffffffffu;
    record = 0x00894240u;
    do {
        const uint32_t link = GP4_FIELD(uint32_t, record, 0x44);
        if (link != 0u) {
            bool pick = false;
            if (record < GP4_GLOBAL(uint32_t, 0x00866f10)) {
                if (link >= GP4_GLOBAL(uint32_t, 0x00866ed4) && link <= GP4_GLOBAL(uint32_t, 0x008684f4)) {
                    low = record;
                    pick = true;
                }
            } else if (link >= GP4_GLOBAL(uint32_t, 0x008684f0) && link <= GP4_GLOBAL(uint32_t, 0x00866ed0)) {
                high = record;
                pick = true;
            }
            if (pick) {
                GP4_FIELD(uint16_t, record, 0x48) |= 0x1000u;
                GP4_FIELD(uint32_t, record, 0x2c) |= 0x80000000u;
                c.eax = link;
                c.edi = record;
                c.edx = 0x80000000u;
                gp4::call_regs(0x00559be4, c);
            }
        }
        record += 0x160u;
    } while (record <= GP4_GLOBAL(uint32_t, 0x00866ecc));

    GP4_FIELD(uint32_t, low, 0x2c) &= 0x7fffffffu;
    const uint32_t cleared = GP4_FIELD(uint32_t, high, 0x2c) & 0x7fffffffu;
    GP4_FIELD(uint32_t, high, 0x2c) = cleared;

    // popal: every register comes back, the flags stay.
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(cleared));
}
GP4_IMPL(0x00559c37, FUN_00559c37, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=ring_008943a0; gfields={0x00866ed0:u32{=0x8947c0}, 0x008684f0:u32{=0x8943a0,0x894500,0x894660,0x8947c0}, 0x00866ed4:u32{=0x894d40,0x894ea0}, 0x008684f4:u32{=0x894ea0,0x895000,0x895160,0x8952c0}, 0x00866f10:u32{=0x8943a0,0x894500,0x894660,0x8947c0,0x894920}, 0x00891500:u32{=0x894ea0,0x894ea0,0x894ec0}, 0x00866ecc:u32{=0x894920,0x894a80,0x895160,0x895420,0x8956e0}, 0x00866ef8:u32{=0x896760,0x8968c0,0x896a20}, 0x00866ec4:u32{=0x2c0,0x420,0x580}, 0x00866f00:u32{=0x8943a0,0x894660,0x894a80,0x894be0,0x894d40,0x8952c0,0x895f20,0x8961e0,0x896b80,0x896ce0}, 0x00866f04:u32{=0x8943a0,0x894500,0x894500,0x894500,0x894660,0x894920,0x894a80,0x894d40,0x894ea0,0x8952c0,0x895580,0x895f20,0x8961e0}, 0x00891504:u32{=0x8943a0,0x8943a0,0x8943a0,0x894500,0x894660,0x8947c0,0x894920},0x0089426c*34/0x160:u32, 0x00894270*34/0x160:u32, 0x00894274*34/0x160:u32, 0x00894278*34/0x160:u32, 0x0089427c*34/0x160:u32, 0x00894280*34/0x160:u32, 0x00894288*34/0x160:u16, 0x00894284:u32{=0x894ea0}, 0x008943e4:u32{=0,0,0,0x8952c0,0x895000,0x8943a0}, 0x00894544*3/0x160:u32{=0x8947c0,0x894920,0x894a80,0x894be0,0x894d40}, 0x00894964:u32{=0x8947c0}, 0x00894ac4:u32{=0x8947c0,0x894920,0x894a80,0x894be0,0x894d40}, 0x00894c24*2/0x160:u32{=0,0,0x8943a0,0x894500,0x894660,0x8947c0,0x894920,0x894a80,0x894be0,0x894d40,0x894ea0,0x895000,0x895160,0x8952c0}, 0x00894ee4:u32{=0x8947c0,0x894920,0x894a80,0x894be0,0x894d40}, 0x00894f04:u32{=0x8947c0,0x894920,0x894a80,0x894be0,0x894d40}, 0x00895044*16/0x160:u32{=0,0,0x8943a0,0x894500,0x894660,0x8947c0,0x894920,0x894a80,0x894be0,0x894d40,0x894ea0,0x895000,0x895160,0x8952c0}, 0x00896644*3/0x160:u32{=0x8947c0,0x894920,0x894a80,0x894be0,0x894d40}, 0x00896a64*6/0x160:u32{=0,0,0x8943a0,0x894500,0x894660,0x8947c0,0x894920,0x894a80,0x894be0,0x894d40,0x894ea0,0x895000,0x895160,0x8952c0}}")
