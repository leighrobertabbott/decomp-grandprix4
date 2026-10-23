#include <gp4/gp4.h>
#include <gp4/flags.h>

// Message handler (pushal ... popal), twin of 0x0052d959 that draws a slice of the control-binding table: the four
// words +4, +6, +8, +0xa of the record esi are queued as ebx, eax, ebp and ecx through 0x00549db9 (after the bare
// `ret` 0x00531b3d) and 0x0054cd42, then the routine 0x004ff550 (stdcall, two arguments: the pointer [esi + 0xe] to
// a {first row << 4 (+0), last row count << 4 (+4)} descriptor and the 0xc-byte table entry
// 0x0052de19 + 0xc * (descriptor[0] >> 4)) runs under a second pushal/popal. The ecx/edx/eax arithmetic between is
// dead (popal). Every register is restored; the flags are those the callee leaves.
// FUNCTION: GP4 0x0052dca3
void __cdecl FUN_0052dca3(gp4::Regs* r) {
    const uint32_t record = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 10);
    gp4::call_regs(0x00531b3d, c);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x0054cd42, c);

    const uint32_t desc = GP4_FIELD(uint32_t, record, 0xe);
    const uint32_t row = GP4_FIELD(uint32_t, desc, 0) >> 4;
    const uint32_t args[2] = {desc, row * 0xcu + 0x0052de19u};
    gp4::call_regs_stdcall(0x004ff550, c, args);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052dca3, FUN_0052dca3, "regs(esi:ptr[0x20]:{4:u16,6:u16,8:u16,0xa:u16,0xe:ptr[0x10]:{0:u32{=0,0x10,0x20,0x50,0xa0}, 4:u32{=0,0x10,0x20,0x50}}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+script_all_00835846; gfields={0x007ab55a*6/2:u16{=0}, 0x0082464c*35/2:u16{=0}}")
