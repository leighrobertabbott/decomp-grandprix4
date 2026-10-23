#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws one text line for each of the 22 slots of the byte table at 0x007c31dc (the loop counter is the dword
// [0x00822280]). A slot byte of 0 is skipped; otherwise (byte & 0x3f) - 1 indexes the signed dword table at
// 0x007c3208 and the slot is drawn only when that value is above -1000. The drawn colour argument is 0 unless
// the latch [0x00831d65] is 0xff and the slot lookup 0x00549976 (al = the slot byte) answers anything but 0xff,
// in which case 0x00549c8a supplies it; it goes to 0x00546672 (stdcall, one argument). The slot number + 1 is
// formatted into 0x00823100 (0x00546740, edi = the buffer), the position (0x4f, slot + 7) is set with 0x00546293
// (stdcall, two arguments) and the text is drawn from esi = 0x00823100 (0x005461e9). One register block is threaded
// through every call; the flags are those of the final `cmp eax, 0x16` (equal).
// FUNCTION: GP4 0x00549beb
void __cdecl FUN_00549beb(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint32_t, 0x00822280) = 0u;
    for (;;) {
        uint32_t index = GP4_GLOBAL(uint32_t, 0x00822280);
        const uint32_t slot = GP4_FIELD(uint8_t, 0x007c31dcu, index);
        c.eax = (index & ~0xffu) | slot;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(slot));
        if (slot != 0u) {
            c.eax = c.eax & 0x3fu;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.eax, c.eflags));
            c.eax = c.eax - 1u;
            const int32_t limit = GP4_FIELD(int32_t, 0x007c3208u, c.eax * 4u);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(static_cast<uint32_t>(limit), 0xfffffc18u));
            if (limit > -1000) {
                const uint32_t latch = GP4_GLOBAL(uint8_t, 0x00831d65);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(latch, 0xffu));
                if (latch == 0xffu) {
                    index = GP4_GLOBAL(uint32_t, 0x00822280);
                    c.eax = (index & ~0xffu) | GP4_FIELD(uint8_t, 0x007c31dcu, index);
                    gp4::call_regs(0x00549976, c);
                    const uint32_t found = c.eax & 0xffu;
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(found, 0xffu));
                    if (found == 0xffu) {
                        c.eax = 0u;
                    } else {
                        gp4::call_regs(0x00549c8a, c);
                    }
                } else {
                    c.eax = 0u;
                }
                const uint32_t colour[1] = {c.eax};
                gp4::call_regs_stdcall(0x00546672, c, colour);

                c.edi = 0x00823100u;
                c.eax = GP4_GLOBAL(uint32_t, 0x00822280);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.eax, c.eflags));
                c.eax = c.eax + 1u;
                gp4::call_regs(0x00546740, c);

                c.eax = GP4_GLOBAL(uint32_t, 0x00822280);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, 7u));
                c.eax = c.eax + 7u;
                const uint32_t position[2] = {0x4fu, c.eax};
                gp4::call_regs_stdcall(0x00546293, c, position);

                c.esi = 0x00823100u;
                gp4::call_regs(0x005461e9, c);
            }
        }
        const uint32_t counter = GP4_GLOBAL(uint32_t, 0x00822280);
        GP4_GLOBAL(uint32_t, 0x00822280) = counter + 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(counter, c.eflags));
        c.eax = GP4_GLOBAL(uint32_t, 0x00822280);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0x16u));
        if (c.eax == 0x16u) {
            break;
        }
    }
    *r = c;
}
GP4_IMPL(0x00549beb, FUN_00549beb, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846+keys_00831d67+cur_00549849+tabs_00831d1c+cursor_00545f09+surf_0054654a; gfields={0x007c31dc*22/1:u8{=0,1,2,3,5,0x3f,0x41,0x7f,0xc1}, 0x007c3208*64/4:i32{=-2000,-1001,-1000,-999,0,5,1000}, 0x00831d65:u8{=0xff,0xff,0}}; emu=skip:win32 TextOutA")
