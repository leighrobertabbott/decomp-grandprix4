#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu wait loop: while both link bytes [0x007a97a3] and [0x0081d696] differ from 0xff, loads preset 2,
// reads the held-button mask edx from 0x0052be64, stores the screen kind (0x405, or 0x186 when
// (state ^ mask) & mask & 0xfff is nonzero) into the record (0x0081da33, or 0x0081da1f when
// [0x007ad898] == 5) at +0x10, runs the screen 0x0053c8c8 and maps its result bit 0 through the byte
// table 0x0081dca3 to the next preset id. A preset id other than 2 leaves the loop; otherwise the mask
// is polled (0x0052b81a) and the loop repeats while a requested button is still not held. Always ends by
// setting [0x0081d696] = 0xff. Registers and flags thread through the callees.
// FUNCTION: GP4 0x0052bd4f
void __cdecl FUN_0052bd4f(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t first = GP4_GLOBAL(uint8_t, 0x007a97a3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(first, 0xffu));
    if (first != 0xffu) {
        const uint8_t second = GP4_GLOBAL(uint8_t, 0x0081d696);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(second, 0xffu));
        if (second != 0xffu) {
            for (;;) {
                c.eax = 2u;
                GP4_GLOBAL(uint8_t, 0x007ab544) = 2u;
                gp4::call_regs(0x0052b96d, c);
                gp4::call_regs(0x0052e131, c);
                gp4::call_regs(0x0052b942, c);
                gp4::call_regs(0x0052be64, c);

                uint32_t record = 0x0081da33u;
                if (GP4_GLOBAL(uint32_t, 0x007ad898) == 5u) {
                    record = 0x0081da1fu;
                }
                c.esi = record;
                c.ebx = 0x405u;
                uint32_t pending = ((GP4_GLOBAL(uint32_t, 0x007ab0ec) ^ c.edx) & c.edx) & 0xfffu;
                c.eax = pending;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(pending));
                if (pending != 0u) {
                    c.ebx = 0x186u;
                }
                GP4_FIELD(uint32_t, record, 0x10) = c.ebx;
                gp4::call_regs(0x0053c8c8, c);

                const uint32_t bit = c.eax & 1u;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bit));
                c.ebx = 0x0081dca3u;
                const uint8_t next = GP4_ARRAY(const uint8_t, 0x0081dca3)[bit];
                c.eax = (c.eax & 0xffffff00u) | next;
                GP4_GLOBAL(uint8_t, 0x007ab544) = next;
                c.eax = next;
                gp4::call_regs(0x0052b96d, c);
                gp4::call_regs(0x0052e131, c);
                gp4::call_regs(0x0052b942, c);

                const uint8_t kind = GP4_GLOBAL(uint8_t, 0x007ab544);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(kind, 2u));
                if (kind != 2u) {
                    break;
                }
                gp4::call_regs(0x0052be64, c);
                gp4::call_regs(0x0052b81a, c);
                gp4::call_regs(0x0052be64, c);

                pending = ((GP4_GLOBAL(uint32_t, 0x007ab0ec) ^ c.edx) & c.edx) & 0xfffu;
                c.eax = pending;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(pending));
                if (pending == 0u) {
                    break;
                }
            }
        }
    }
    GP4_GLOBAL(uint8_t, 0x0081d696) = 0xffu;
    *r = c;
}
GP4_IMPL(0x0052bd4f, FUN_0052bd4f, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+captions_0052e131+presets_007ab5b4; gfields={0x00a562e9:u8{=0,1}, 0x00835846*0x410/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x007ab0f1:u8{=0,1,0xff}, 0x007a97a3:u8{=0,1,0xff}, 0x0081d696:u8{=0,1,0xff}, 0x007ad898:u32{=0,5}, 0x0081da23:u32{=0xffffffff,0,1}, 0x0081da37:u32{=0xffffffff,0,1}, 0x0081da2b:u32[0..0x3ff], 0x0081da3f:u32[0..0x3ff], 0x007ab0ec:u32{=0,0xfff,0x40,0x1000,0xffffffff}}; emu=skip:win32 PeekMessageA")
