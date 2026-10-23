#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws a screen's caption and statistics block (`pushal ... popal`: every register comes back, the flags are those
// of the last callee). esi on entry is a text id; it is kept (push/pop) and drawn by 0x0054d1a2 once the cursor is
// set. Sequence: the two frame-cell hand-offs 0x00527fd4 (eax = 1 and 0x16a), colour 0x7fff (0x0054cc96) with the
// cursor at x = 0xc8, y = 0x42 (0x0054cb7e) for the caption (text id esi); the empty rectangle hook 0x00531b3c
// (0xb0, 0xbd, 0x26f, 0x215); colour 0x7fff and line y = 0xe7 with text id 0x269; colour 0x1f1f and line y = 0xcd with
// the circuit line 0x00527c47; colour 0x7fff and the driver lines 0x00527bfa; line y = 0x1eb with text id 0x5df and
// the empty rectangle hook 0x00531b2c (0xbf, 0x11a, 0x260, 0x1e4).
// FUNCTION: GP4 0x00527b1e
void __cdecl FUN_00527b1e(gp4::Regs* r) {
    const uint32_t item = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x00531b3e, c);
    c.eax = 1u;
    gp4::call_regs(0x00527fd4, c);
    c.eax = 0x16au;
    gp4::call_regs(0x00527fd4, c);
    c.eax = 5u;
    gp4::call_regs(0x0054cb71, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    c.ebx = 0xc8u;
    c.eax = 0x42u;
    gp4::call_regs(0x0054cb7e, c);
    c.esi = item;
    gp4::call_regs(0x0054d1a2, c);
    c.ebx = 0xb0u;
    c.eax = 0xbdu;
    c.ebp = 0x26fu;
    c.ecx = 0x215u;
    gp4::call_regs(0x00531b3c, c);
    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    c.eax = 0xe7u;
    gp4::call_regs(0x0054cbd1, c);
    c.esi = 0x269u;
    gp4::call_regs(0x0054d1a2, c);
    c.eax = 0x1f1fu;
    gp4::call_regs(0x0054cc96, c);
    c.eax = 0xcdu;
    gp4::call_regs(0x0054cbd1, c);
    gp4::call_regs(0x00527c47, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    gp4::call_regs(0x00527bfa, c);
    c.eax = 0x1ebu;
    gp4::call_regs(0x0054cbd1, c);
    c.esi = 0x5dfu;
    gp4::call_regs(0x0054d1a2, c);
    c.ebx = 0xbfu;
    c.eax = 0x11au;
    c.ebp = 0x260u;
    c.ecx = 0x1e4u;
    gp4::call_regs(0x00531b2c, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00527b1e, FUN_00527b1e, "regs(ebx:u32, ecx:u32, edx:u32, esi:u32[0..7]) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+textout_0054d211; gfields={0x007ad894:u32[0..3], 0x008174a0:u32[0..3], 0x00835b12:ptr[64]:u8{=0,0x20,0x41,0x42}, 0x0083595e*3/4:ptr[64]:u8{=0,0x20,0x41,0x42}, 0x008361ea:ptr[64]:u8{=0,0x20,0x41,0x42}, 0x0083620a:ptr[64]:u8{=0,0x20,0x41,0x42}, 0x00836fc2:ptr[64]:u8{=0,0x20,0x41,0x42}, 0x00838236*4/4:ptr[64]:u8{=0,0x20,0x41,0x42}, 0x008383ce*4/4:ptr[64]:u8{=0,0x20,0x41,0x42}, 0x0083862e*4/4:ptr[64]:u8{=0,0x20,0x41,0x42}}")
