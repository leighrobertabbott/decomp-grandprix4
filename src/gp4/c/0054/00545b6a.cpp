#include <gp4/gp4.h>
#include <gp4/flags.h>

// Builds and draws the status line for the number eax: the cursor is placed with the stdcall pair
// (0x28, 4) (0x00546293), the text script 0xc1 is expanded at 0x00823100, the number is printed
// right behind it as plain decimal (bh = 0: no padding, unsigned; 0x0054642c), a blank follows, then
// the text script 0xc3 (when the word [0x007c2e96] is 1) or 0xc4 and the script 0xc2; the finished
// text goes to the drawer 0x005461b9. eax is saved around the cursor call (push eax / pop eax);
// every other register and the flags are what the callees leave.
// FUNCTION: GP4 0x00545b6a
void __cdecl FUN_00545b6a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t number = c.eax;
    const uint32_t cursor[2] = {0x28u, 4u};
    gp4::call_regs_stdcall(0x00546293, c, cursor);

    c.edi = 0x00823100u;
    c.esi = 0xc1u;
    gp4::call_regs(0x0054d798, c);

    c.eax = number;
    c.ebx &= ~0xff00u;
    gp4::call_regs(0x0054642c, c);

    GP4_FIELD(uint8_t, c.edi, 0) = 0x20;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.edi, c.eflags));
    c.edi += 1u;

    const uint32_t mode = GP4_GLOBAL(uint16_t, 0x007c2e96);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(mode, 1u));
    c.esi = (mode == 1u) ? 0xc3u : 0xc4u;
    gp4::call_regs(0x0054d798, c);

    c.esi = 0xc2u;
    gp4::call_regs(0x0054d798, c);

    c.esi = 0x00823100u;
    gp4::call_regs(0x005461b9, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x00545b6a, FUN_00545b6a, "regs(eax:u32{0,1,5,9,10,99,100,12345,0xffff,0xfffffffb,0xffffffff,0x7fffffff,0x80000000}, ebx:u32, ecx:u32, edx:u32, esi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846+surf_0054654a+cursor_00545f09; gfields={0x007c2e96:u16{0,1,1,2}, 0x00b1bf80:u32[0..2], 0x007ab53c:u8[1..255]}")
