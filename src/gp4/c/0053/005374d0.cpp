#include <gp4/gp4.h>
#include <gp4/flags.h>

// Selects the datalog/replay mode 1, 2 or 4. The argument is loaded into eax after a `pushal`; any other
// value leaves through `leave` WITHOUT the matching `popal`, so eax then holds the argument and the flags
// those of the last `cmp`. For a valid mode the mode goes to [0x0082979c] and the passes 0x005378b6,
// 0x005377d7, 0x00538c2b and 0x00538d70 run with eax = the mode; `popal` then restores every register and
// only the flags of the last flag writer remain. One register block is threaded through the callees.
// FUNCTION: GP4 0x005374d0
void __cdecl FUN_005374d0(gp4::Regs* r, int32_t arg0) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t mode = static_cast<uint32_t>(arg0);
    c.eax = mode;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(mode, 1u));
    if (mode != 1u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(mode, 2u));
        if (mode != 2u) {
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(mode, 4u));
            if (mode != 4u) {
                r->eax = mode;
                r->eflags = c.eflags;
                return;
            }
        }
    }
    GP4_GLOBAL(uint32_t, 0x0082979c) = mode;
    gp4::call_regs(0x005378b6, c);
    gp4::call_regs(0x005377d7, c);
    gp4::call_regs(0x00538c2b, c);
    gp4::call_regs(0x00538d70, c);
    r->eflags = c.eflags;
}
GP4_IMPL(0x005374d0, FUN_005374d0, "regs(eax:u32, arg0:i32{=1,2,4,3,0,5}) -> (eax, cf, pf, af, zf, sf, of); pop=4; globals=fuzz:i32+layout=pool_00538a24+desc_00538d70; gfields={0x00829840*3/0x28:u32{=0,1,2,0xffffffff}, 0x008298b8:u32{=0xffffffff}, 0x00829848*3/0x28:u32{=0,1,2,5,7,0x80,0x81,0xf0,0x8000,0x8001}, 0x0082984d*3/0x28:u8{=0,0x40,0x80,0xc0,0x80,0x80,0x80,0xff}, 0x00829850*3/0x28:u32{=0,1,2}, 0x00829854*3/0x28:u32{=0,0x1234,0x40000}, 0x0081e5c4:u32{=0,0x20,0x21,0x30,0x31,0x40,0x41,0x100}, 0x00829778:u8{=0xff,0xff,0xff,0}, 0x00829777:u8{=0,1,2,2}, 0x00829779:u8{=0xff,0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x008298c5*8/0x28:u8{=0,0x80,0xff,0x7f,1,0x80,0x80}, 0x008298cc*8/0x28:u32{=0,0,0x1234,0x10000,0xffffffff}, 0x008299e0:u32, 0x007a8e1c:u32{=0,1,5,0x20}, 0x007a8e20:u32{=0,1,5,0x20}, 0x007a8e24:u32{=0,1,0x10}, 0x006b35f0:u32}")
