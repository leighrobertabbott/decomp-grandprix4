#include <gp4/gp4.h>
#include <gp4/flags.h>

// Pushal/popal register routine: every register comes back unchanged, so only the flags of the
// last flag writer, the memory writes and the callees' effects remain.
//
// Plot-line drawing: after handing [0x008312db] and [0x008310c4] to the stdcall 0x004fe2c0, the list
// of 0x1b-byte channel points is picked from [0x006975cc] when [0x008312cc] is not -1, else from
// [0x00831383] when [0x008312d0] is not -1 (null: nothing drawn). The points start at list + 0x20.
// For every point (word +0 = value) the colour word is chosen: outside [[0x0082fcf1], [0x0082fcf5]]
// 0x1100; inside, 0x2a80 outside the (unsigned-ordered) pair [[0x0082fcd0], [0x0082fcd8]], else
// 0x43e0. A changed colour is stored by 0x00531af4 (and remembered in 0x008310b8, -1 at the start).
// The point's screen position is x = byte +0x19 + [0x008310bc] + 8, y = 0x188 - byte +0x1a; from the
// second point on a line from the previous position (kept at 0x0083138b/0x0083138f) goes through
// 0x00531b0a. The loop runs [0x008312db] times (at least once). The flags are those of the last
// compare (0x0054cb71 leaves them alone).
// FUNCTION: GP4 0x005428ab
void __cdecl FUN_005428ab(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::stdcall_<0x004fe2c0, void>(GP4_GLOBAL(uint32_t, 0x008312db), GP4_GLOBAL(uint32_t, 0x008310c4));
    GP4_GLOBAL(uint8_t, 0x008310b7) = 0xff;

    uint32_t arith;
    uint32_t list = 0;
    const uint32_t chan = GP4_GLOBAL(uint32_t, 0x008312cc);
    arith = gp4::flags::sub32(chan, 0xffffffffu);
    if (chan != 0xffffffffu) {
        list = GP4_GLOBAL(uint32_t, 0x006975cc);
        arith = gp4::flags::logic32(list);
    } else {
        const uint32_t chan2 = GP4_GLOBAL(uint32_t, 0x008312d0);
        arith = gp4::flags::sub32(chan2, 0xffffffffu);
        if (chan2 != 0xffffffffu) {
            list = GP4_GLOBAL(uint32_t, 0x00831383);
            arith = gp4::flags::logic32(list);
        }
    }

    if (list != 0u) {
        uint32_t point = list + 0x20u;
        GP4_GLOBAL(int32_t, 0x008310b8) = -1;
        uint32_t index = 0;
        do {
            const int32_t value = static_cast<int32_t>(GP4_FIELD(uint16_t, point, 0));
            int32_t colour;
            if (value < GP4_GLOBAL(int32_t, 0x0082fcf1) || value > GP4_GLOBAL(int32_t, 0x0082fcf5)) {
                colour = 0x1100;
            } else {
                uint32_t lo = GP4_GLOBAL(uint32_t, 0x0082fcd0);
                uint32_t hi = GP4_GLOBAL(uint32_t, 0x0082fcd8);
                if (lo > hi) {
                    const uint32_t t = lo;
                    lo = hi;
                    hi = t;
                }
                if (value < static_cast<int32_t>(lo) || value > static_cast<int32_t>(hi)) {
                    colour = 0x2a80;
                } else {
                    colour = 0x43e0;
                }
            }
            if (colour != GP4_GLOBAL(int32_t, 0x008310b8)) {
                gp4::Regs s = c;
                s.eax = static_cast<uint32_t>(colour);
                gp4::call_regs(0x00531af4, s);
                GP4_GLOBAL(int32_t, 0x008310b8) = colour;
            }

            const uint32_t x = GP4_FIELD(uint8_t, point, 0x19) + GP4_GLOBAL(uint32_t, 0x008310bc) + 8u;
            const uint32_t y = 0x188u - GP4_FIELD(uint8_t, point, 0x1a);
            if (index != 0u) {
                gp4::Regs s = c;
                s.eax = y;
                s.ebx = x;
                s.ebp = GP4_GLOBAL(uint32_t, 0x0083138b);
                s.ecx = GP4_GLOBAL(uint32_t, 0x0083138f);
                gp4::call_regs(0x00531b0a, s);
            }
            GP4_GLOBAL(uint32_t, 0x0083138b) = x;
            GP4_GLOBAL(uint32_t, 0x0083138f) = y;
            point += 0x1bu;
            index += 1u;
            arith = gp4::flags::sub32(index, GP4_GLOBAL(uint32_t, 0x008312db));
        } while (index < GP4_GLOBAL(uint32_t, 0x008312db));
    }

    c.eax = 1u;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    gp4::call_regs(0x0054cb71, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x005428ab, FUN_005428ab, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x008312cc:i32{=-1,0,1}, 0x008312d0:i32{=-1,0,1}, 0x006975cc:nptr[0x400]:bytes, 0x00831383:nptr[0x400]:bytes, 0x008312db:u32[0..6], 0x0082fcf1:i32[0..20000], 0x0082fcf5:i32[40000..65535], 0x0082fcd0:u32[0..65535], 0x0082fcd8:u32[0..65535]}")
