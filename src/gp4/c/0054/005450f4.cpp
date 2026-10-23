#include <gp4/gp4.h>
#include <gp4/flags.h>

// Race-time line: edi points at the text buffer 0x00823100. When the byte [0x008222ec] is 0xff and
// [0x00822280] is nonzero the time eax is first reduced by the dword [0x00831a41] (a negative result
// ends the routine at once; otherwise a '+' is written by 0x0054daa5). The time (eax) is then
// formatted as "H M S.mmm" at edi (0x00545d7f, ebp = 0), the font object [0x00b1bf20] is selected
// (stdcall 0x00546636), the text at 0x00823100 is drawn (0x005461e9) and the object [0x00b1bf24]
// selected again. Registers and flags are what the callees leave.
// FUNCTION: GP4 0x005450f4
void __cdecl FUN_005450f4(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.edi = 0x00823100u;
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x008222ec);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        const uint32_t active = GP4_GLOBAL(uint32_t, 0x00822280);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(active, 0u));
        if (active != 0u) {
            const uint32_t start = GP4_GLOBAL(uint32_t, 0x00831a41);
            const uint32_t time = c.eax;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(time, start));
            c.eax = time - start;
            if (static_cast<int32_t>(time) < static_cast<int32_t>(start)) {
                r->eax = c.eax;
                r->edi = c.edi;
                r->eflags = c.eflags;
                return;
            }
            gp4::call_regs(0x0054daa5, c);
        }
    }

    c.ebp = 0u;
    gp4::call_regs(0x00545d7f, c);

    const uint32_t first[1] = {GP4_GLOBAL(uint32_t, 0x00b1bf20)};
    gp4::call_regs_stdcall(0x00546636, c, first);

    c.esi = 0x00823100u;
    gp4::call_regs(0x005461e9, c);

    const uint32_t second[1] = {GP4_GLOBAL(uint32_t, 0x00b1bf24)};
    gp4::call_regs_stdcall(0x00546636, c, second);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x005450f4, FUN_005450f4, "regs(eax:u32{0,1,500,999,1000,1001,59999,60000,3599999,3600000,3660000,0x3e7ffff,0x3e80000,0x3e80001,0xffffffff,0x80000000}, ebx:u32, ecx:u32, edx:u32, esi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846+cursor_00545f09+surf_0054654a; gfields={0x008222ec:u8{0xff,0xff,0xff,0,1}, 0x00822280:u32{=0,1,2}, 0x00831a41:u32{=0,1,500,1000,59999,3600000}}; emu=skip:win32 TextOutA")
