#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu-item label step (pushal/popal wrapper). The text id is 0x0b37 when the dword [0x007ad898] is 5, else the
// word [0x007ad89e] + 0x8aa. 0x0054d1ad replaces the id by the string address, 0x0054d7c0 expands it into the
// buffer edi = 0x00823100, and the label draw 0x0053bf57 runs with esi = the item record (saved around the
// lookup) and edx = the buffer. popal restores every general register; the flags are those the label draw leaves.
// FUNCTION: GP4 0x0053c0f9
void __cdecl FUN_0053c0f9(gp4::Regs* r) {
    const uint32_t item = r->esi;
    const uint32_t mode = GP4_GLOBAL(uint32_t, 0x007ad898);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    uint32_t id;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(mode, 5u));       // cmp [0x7ad898], 5
    if (mode == 5u) {
        id = 0xb37u;
    } else {
        const uint32_t sel = GP4_GLOBAL(uint16_t, 0x007ad89e);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(sel, 0x8aau));
        id = sel + 0x8aau;
    }
    c.eax = id;
    c.esi = id;
    gp4::call_regs(0x0054d1ad, c);
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, c);
    c.esi = item;
    c.edx = 0x00823100u;
    gp4::call_regs(0x0053bf57, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053c0f9, FUN_0053c0f9, "regs(ebx:u32, ecx:u32, esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16,0xc:u8{=0,1,2},0x1f:u8{=0,0x10,0x20,0x30,0x80,0x90,0xa0,0xb0}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846+list_00549db9+pool_00549db9+textout_0054d211; gfields={0x007ad898:u32{=0,1,2,3,4,5,5,6}, 0x007ad89e:u16{=0,1,2,0x10,0x100,0x200,0x394}, 0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
