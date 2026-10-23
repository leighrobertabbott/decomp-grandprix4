#include <gp4/gp4.h>
#include <gp4/flags.h>

// Opens a message dialog from a 5-dword request record at esi: +0 / +4 / +8 are the button-caption text
// indices (-1 = no button), +0xc the body-text index and +0x10 the title-text index. The record address is
// remembered in [0xaa356c]; the text loader 0x004fdec0 is run on it (it ignores the registers: the original
// brackets it with pushal/popal). The dialog template is chosen by the first unused button: ebx == -1 selects
// the one-button record 0x84c830 (0x53e292), else ebp == -1 the two-button record 0x84c8a4 (0x53e2e1), else
// the three-button record 0x84c93e (0x53e355); the two- and three-button records get byte +0xd = 1. The menu
// opener 0x0053c8fa then runs with esi = that record, edi / edx / ebx / eax as the caller left them, and
// ecx / ebp as the layout routine left them; registers and flags come back from it.
// FUNCTION: GP4 0x0054fccd
void __cdecl FUN_0054fccd(gp4::Regs* r) {
    const uint32_t entryEax = r->eax;
    const uint32_t entryEbx = r->ebx;
    const uint32_t entryEdx = r->edx;
    const uint32_t entryEdi = r->edi;
    const uint32_t request = r->esi;

    gp4::Regs c = *r;
    c.eax = GP4_FIELD(uint32_t, request, 0);
    c.ebx = GP4_FIELD(uint32_t, request, 4);
    c.ebp = GP4_FIELD(uint32_t, request, 8);
    c.ecx = GP4_FIELD(uint32_t, request, 0xc);
    c.edx = GP4_FIELD(uint32_t, request, 0x10);
    GP4_GLOBAL(uint32_t, 0x00aa356c) = request;

    gp4::stdcall_<0x004fdec0, int32_t>(request);

    if (c.ebx == 0xffffffffu) {
        c.eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(c.ebx, 0xffffffffu));
        gp4::call_regs(0x0053e292, c);
        c.esi = 0x0084c830u;
    } else {
        c.eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(c.ebp, 0xffffffffu));
        if (c.ebp == 0xffffffffu) {
            gp4::call_regs(0x0053e2e1, c);
            c.esi = 0x0084c8a4u;
        } else {
            gp4::call_regs(0x0053e355, c);
            c.esi = 0x0084c93eu;
        }
        GP4_FIELD(uint8_t, c.esi, 0xd) = 1;
    }

    c.edi = entryEdi;
    c.edx = entryEdx;
    c.ebx = entryEbx;
    c.eax = entryEax;
    gp4::call_regs(0x0053c8fa, c);
    *r = c;
}
GP4_IMPL(0x0054fccd, FUN_0054fccd, "regs(eax:u32, ebx:u32, edx:u32{0,1,2,0x101}, edi:ptr[0x40]:bytes, esi:ptr[0x40]:{0:i32{=-1,0,1,0xc3f}, 4:i32{=-1,2,0xc3e}, 8:i32{=-1,3}, 0xc:i32[0..0xc3f], 0x10:i32[0..0xc3f]}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=script_all_00835846; gfields={0x00abc07c:u32{=0,1}}; emu=skip:win32 PeekMessageA")
