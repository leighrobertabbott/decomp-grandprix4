#include <gp4/gp4.h>
#include <gp4/flags.h>

// Message handler (pushal ... popal): the four words +4, +6, +8, +0xa of the record esi are queued as ebx, eax,
// ebp and ecx through the sorted-pool insert 0x00549db9 (0x00531b3d is a bare `ret`), then the routine 0x004ff590
// is run (stdcall, two arguments: the table at 0x0052de19 in the code segment and the count byte [0x00824649])
// under a second pushal/popal. Every register is restored; the flags are those the callee leaves.
// FUNCTION: GP4 0x0052d959
void __cdecl FUN_0052d959(gp4::Regs* r) {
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
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x00531b3d, c);

    const uint32_t count = GP4_GLOBAL(uint8_t, 0x00824649);
    const uint32_t args[2] = {0x0052de19u, count};
    gp4::call_regs_stdcall(0x004ff590, c, args);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052d959, FUN_0052d959, "regs(esi:ptr[0x10]:{4:u16,6:u16,8:u16,0xa:u16}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9; gfields={0x007ab55a*6/2:u16{=0}, 0x00824649:u8{=0,1,5,12,13,14,30}, 0x00836912:ptr[0x120]:u8{=0,0x20,0x41,0x14,0x15,0x0a,0x0e,0x01,0x05}}")
