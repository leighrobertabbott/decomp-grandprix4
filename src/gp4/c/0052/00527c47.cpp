#include <gp4/gp4.h>
#include <gp4/flags.h>

// Builds a text line in the buffer 0x00823100 and draws it. 0x0054dc18 writes the control prefix
// (edi = the buffer), then the text scripts of ids [0x007ad894] + 0xae2, 0x271, [0x007ad894] + 0xb7a,
// 0xb3 and [0x007ad894] + 0xa7c are expanded at edi by the interpreter 0x0054d798 (esi = the id);
// 0x0054dc27 closes the sequence, and the text (esi = 0x00823100) is measured by 0x0054d6f9 and
// drawn by 0x0054d211. Registers and flags come back as the last callee leaves them.
// FUNCTION: GP4 0x00527c47
void __cdecl FUN_00527c47(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    c.edi = 0x00823100u;
    gp4::call_regs(0x0054dc18, c);

    const uint32_t base = GP4_GLOBAL(uint32_t, 0x007ad894);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(base, 0xae2u));
    c.esi = base + 0xae2u;
    gp4::call_regs(0x0054d798, c);

    c.esi = 0x271u;
    gp4::call_regs(0x0054d798, c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(base, 0xb7au));
    c.esi = base + 0xb7au;
    gp4::call_regs(0x0054d798, c);

    c.esi = 0xb3u;
    gp4::call_regs(0x0054d798, c);

    const uint32_t again = GP4_GLOBAL(uint32_t, 0x007ad894);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(again, 0xa7cu));
    c.esi = again + 0xa7cu;
    gp4::call_regs(0x0054d798, c);

    gp4::call_regs(0x0054dc27, c);
    c.esi = 0x00823100u;
    gp4::call_regs(0x0054d6f9, c);
    gp4::call_regs(0x0054d211, c);
    *r = c;
}
GP4_IMPL(0x00527c47, FUN_00527c47, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007ad894:u32[0..3], 0x008383ce*4/4:ptr[64]:u8{=0,0x20,0x41,0x42}, 0x0083620a:ptr[64]:u8{=0,0x20,0x41,0x42}, 0x0083862e*4/4:ptr[64]:u8{=0,0x20,0x41,0x42}, 0x00835b12:ptr[64]:u8{=0,0x20,0x41,0x42}, 0x00838236*4/4:ptr[64]:u8{=0,0x20,0x41,0x42}}")
