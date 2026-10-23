#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu setup pass: marks the slot records (0x0053090c), loads gconfig.txt (0x00530931) and runs the
// confirmation menu loop (0x0053081f, which waits through the menu runner and the message pump). The
// registers and flags carry from one call to the next; everything comes back from the last one.
// FUNCTION: GP4 0x0053080f
void __cdecl FUN_0053080f(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0053090c, c);
    gp4::call_regs(0x00530931, c);
    gp4::call_regs(0x0053081f, c);
    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053080f, FUN_0053080f, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=count_007a97a4+upper_00833d18+lower_00833e18+pool_005389b9+surfcopy_00549d55; gfields={0x008272bb:ptr[0x1100]:bytes, 0x008272c3:i32{=0,5,0x20,0x100}, 0x008272c7:i32{=0,5,0x20}, 0x008272cb:i32{=0x20,0x100,0x1000}, 0x008272d6:u8{=0,0xff}, 0x008272d7:u8{=0,0xff}, 0x008272d8:u8{=0,1,2,3,4,5,6,0xff}, 0x0081ea40:u32{=0,0,1}, 0x007aafd3:u8{=0,1,2}, 0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x008293ec:u32{=0xffffffff,0,1}, 0x008293f4:u32[0..0x3ff], 0x008293f8:u32[0..0x3ff], 0x008272e3:u32{=0xffffffff,0,1}, 0x008272eb:u32[0..0x3ff], 0x008272ef:u32[0..0x3ff], 0x0082730b:u32{=0xffffffff,0,1}, 0x00827313:u32[0..0x3ff], 0x00827317:u32[0..0x3ff], 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA+GetPrivateProfileStringA")
