#include <gp4/gp4.h>
#include <gp4/flags.h>

// Script reference with three numbers: skips three digit runs with 0x0054d834 (each returns eax = 0),
// each followed by one terminator byte, keeps the first two values on the stack (edx = the first, ebx =
// the second) and compares the first with 1: when equal ebx and eax (the third) are swapped. Runs the
// interpreter 0x0054d798 with esi = the selected string id (looked up by 0x0054d1ad); esi is restored to
// the position after the third terminator. The other registers and the flags are those the interpreter
// leaves.
// FUNCTION: GP4 0x0054d8a5
void __cdecl FUN_0054d8a5(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054d834, c);
    const uint32_t first = c.eax;
    c.esi += 1u;
    gp4::call_regs(0x0054d834, c);
    const uint32_t second = c.eax;
    c.esi += 1u;
    gp4::call_regs(0x0054d834, c);
    c.esi += 1u;

    c.ebx = second;
    c.edx = first;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(first, 1u));
    if (first == 1u) {
        const uint32_t third = c.eax;
        c.eax = c.ebx;
        c.ebx = third;
    }
    const uint32_t next = c.esi;
    c.esi = c.eax;
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d798, c);
    c.esi = next;
    *r = c;
}
GP4_IMPL(0x0054d8a5, FUN_0054d8a5, "regs(esi:ptr[0x40]:u8{=0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0x20}, edi:ptr[0x100]:bytes) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+script_0054d8a5")
