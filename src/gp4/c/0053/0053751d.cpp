#include <gp4/gp4.h>
#include <gp4/flags.h>

// The shape gate needs the callee addresses as call targets: keep the two alternatives in separate helpers so the
// compiler does not fold them into one call with a selected address.
static __declspec(noinline) void RunPathA(gp4::Regs& c) {
    gp4::call_regs(0x00537b0d, c);
}

static __declspec(noinline) void RunPathB(gp4::Regs& c) {
    gp4::call_regs(0x00537b73, c);
}

// Memory-block step of the heap routines (pushal/popal wrapper: every register is restored). Nothing happens when
// bit 0x8000 of the dword [0x008299b0] or bit 0x80 of the byte [0x008299b5] is set (the flags are those of the
// `test`). Otherwise 0x00537aa8 and 0x0053783e run, and 0x0053783e's carry picks 0x00537b73 (set) or 0x00537b0d. The
// flags are those the last callee leaves.
// FUNCTION: GP4 0x0053751d
void __cdecl FUN_0053751d(gp4::Regs* r) {
    const uint32_t block = 0x008299a8u;
    const uint32_t word = GP4_FIELD(uint32_t, block, 8);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(word & 0x8000u));
    if ((word & 0x8000u) != 0u) {
        return;
    }
    const uint32_t byte = GP4_FIELD(uint8_t, block, 0xd);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(byte & 0x80u));
    if ((byte & 0x80u) != 0u) {
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.edx = block;
    gp4::call_regs(0x00537aa8, c);
    gp4::call_regs(0x0053783e, c);
    if ((c.eflags & gp4::CF) != 0u) {
        RunPathB(c);
    } else {
        RunPathA(c);
    }
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053751d, FUN_0053751d, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (cf, pf, af, zf, sf, of); gfields={0x008299a8:u32{=0,0x10,0x100,0x1000}, 0x008299ac:ptr[0x40]:u8{=0x41,0x42,0x2e,0x74,0x78,0x74,0x5c,0}, 0x008299b0:u32{=0,0x1000,0x2000,0x3000,0x4000,0x6000,0x8000}, 0x008299b4:u8{=0,1,0x7f,0x80,0xff}, 0x008299b5:u8{=0,0,0x80}, 0x008299b8:u32{=0,1,5,100}, 0x008299bc:ptr[0x1100]:bytes, 0x008299c0*16/1:u8{=0,0x41,0x42,0x61,0x20,0x30,0x39,0x5f}, 0x008334d7:u32{=0x0054e232}, 0x008339ae:u8{=0,1,2,0xff}, 0x0081ea2c:u8{=0,0xff}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x0081ea40:u32{=0,0,1}, 0x007aafd3:u8{=0,1,2}, 0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x008293ec:u32{=0xffffffff,0,1}, 0x008293f4:u32[0..0x3ff], 0x008293f8:u32[0..0x3ff], 0x0081ea08*26/1:u8{=0,1,2,3,4,6,7,8,9,10,11,12,13,14,15}, 0x00829778:u8{=0xff,0xff,0xff,0}, 0x00829777:u8{=0,1,2,2}, 0x00829779:u8{=0xff,0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}}")
