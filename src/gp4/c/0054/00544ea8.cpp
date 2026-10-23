#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws a time (eax, in milliseconds) as text: the buffer cursor edi starts at 0x00823100. When the mode byte
// [0x008222ec] is 0xff and the clock [0x00822280] is nonzero, [0x00831a3d] is subtracted from eax first; a
// result below it (signed) leaves at once with eax = the difference, else a '+' is put in front (0x0054daa5).
// 0x00545d7f then formats eax at the cursor (ebp = 0), the font [0x00b1bf20] is selected (0x00546636), the
// buffer is drawn (0x005461e9, esi = 0x00823100) and the font [0x00b1bf24] is selected again. Registers and
// flags are whatever the last call leaves.
// FUNCTION: GP4 0x00544ea8
void __cdecl FUN_00544ea8(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.edi = 0x00823100u;
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x008222ec);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        const uint32_t clock = GP4_GLOBAL(uint32_t, 0x00822280);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(clock, 0u));
        if (clock != 0u) {
            const uint32_t start = GP4_FIELD(uint32_t, 0x00831a3du, 0);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, start));
            const bool before = static_cast<int32_t>(c.eax) < static_cast<int32_t>(start);
            c.eax = c.eax - start;
            if (before) {
                *r = c;
                return;
            }
            gp4::call_regs(0x0054daa5, c);
        }
    }

    c.ebp = 0u;
    gp4::call_regs(0x00545d7f, c);
    const uint32_t first_font[1] = {GP4_GLOBAL(uint32_t, 0x00b1bf20)};
    gp4::call_regs_stdcall(0x00546636, c, first_font);
    c.esi = 0x00823100u;
    gp4::call_regs(0x005461e9, c);
    const uint32_t second_font[1] = {GP4_GLOBAL(uint32_t, 0x00b1bf24)};
    gp4::call_regs_stdcall(0x00546636, c, second_font);
    *r = c;
}
GP4_IMPL(0x00544ea8, FUN_00544ea8, "regs(eax:u32{0,1,500,999,1000,1001,59999,60000,60001,3599999,3600000,3600001,3661001}, ebx:u32, ecx:u32, edx:u32, esi:u32, ebp:u32) -> (eax, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+script_0052ad37+cursor_00545f09+surf_0054654a; gfields={0x008222ec:u8{=0xff,0xff,0,1}, 0x00822280:u32{=0,1,2}, 0x00831a3d:u32{=0,500,1000,60000,3600000}}")
