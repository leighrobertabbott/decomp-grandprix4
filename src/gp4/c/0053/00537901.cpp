#include <gp4/gp4.h>
#include <gp4/flags.h>

// Walks the 0x28-byte descriptor table at 0x00829840 up to the record whose first dword is -1 and runs
// the block release routine 0x00537918 on every record (edx = the record). pushal/popal restores every
// general register, so only the flags remain: those of the final `cmp dword [edx], -1` (equal).
// FUNCTION: GP4 0x00537901
void __cdecl FUN_00537901(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.edx = 0x00829840u;
    uint32_t id = *reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(c.edx));
    while (id != 0xffffffffu) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(id, 0xffffffffu));
        gp4::call_regs(0x00537918, c);
        c.edx += 0x28u;
        id = *reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(c.edx));
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(id, 0xffffffffu));
}
GP4_IMPL(0x00537901, FUN_00537901, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x00829840*3/0x28:u32{=0,1,0xffffffff}, 0x008298b8:u32{=0xffffffff}, 0x0082984d*3/0x28:u8{=0,0x40,0x80,0xc0,0xff}, 0x00829850*3/0x28:u32{=0,1,2,5}, 0x00829854*3/0x28:ptr[0x40]:bytes}")
