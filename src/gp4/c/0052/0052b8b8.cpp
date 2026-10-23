#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sends the 0x24-byte block 0x00822300 (a copy of 0x007ab548 made by 0x0052b91e) through the link writer
// 0x0054b10c with dl = 0x1a, al = the result of 0x0054b6ff (the byte 0x007aafdb, flipped unless the
// selector 0x007ab1a0 is 0xff), ebx = 0x00822300 and ecx = 0x24. Only runs when the byte [0x007aafd3] is
// 0xff; a smaller byte returns with the flags of `cmp byte [0x7aafd3], 0xff`. When the selector
// [0x007ab1a0] is not 0xff afterwards, 0x0052b930 runs (its flags are the `cmp`). Registers and flags
// come back as the last callee leaves them.
// FUNCTION: GP4 0x0052b8b8
void __cdecl FUN_0052b8b8(gp4::Regs* r) {
    const uint8_t gate = GP4_GLOBAL(uint8_t, 0x007aafd3);
    const uint32_t arith = gp4::flags::sub8(gate, 0xffu);
    if (gate < 0xffu) {
        r->eflags = gp4::flags::merge(r->eflags, arith);
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    gp4::call_regs(0x0052b91e, c);
    c.ebx = 0x00822300u;
    c.ecx = 0x24u;
    gp4::call_regs(0x0054b6ff, c);
    c.edx = (c.edx & 0xffffff00u) | 0x1au;
    gp4::call_regs(0x0054b10c, c);
    const uint8_t selector = GP4_GLOBAL(uint8_t, 0x007ab1a0);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(selector, 0xffu));
    if (selector != 0xffu) {
        gp4::call_regs(0x0052b930, c);
    }
    *r = c;
}
GP4_IMPL(0x0052b8b8, FUN_0052b8b8, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007aafd3:u8{=0xff,0xff,0xfe,0}, 0x007ab1a0:u8{=0xff,0xff,0,1}}; emu=skip:win32 PeekMessageA")
