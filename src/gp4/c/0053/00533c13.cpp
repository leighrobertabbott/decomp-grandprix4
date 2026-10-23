#include <gp4/gp4.h>
#include <gp4/flags.h>

// Runs the two-step latch only while the byte [0x0082fd6c] is zero: [0x0082fd6d] = 1, 0x0054a78b,
// two reads of the key queue (0x0053c374), [0x0082fd6d] = 0xff, 0x0054a78b again. Registers and flags
// thread through the callees (the key queue reads change only edi); with the byte non-zero the flags
// are those of `cmp byte [0x82fd6c], 0`.
// FUNCTION: GP4 0x00533c13
void __cdecl FUN_00533c13(gp4::Regs* r) {
    const uint8_t gate = GP4_GLOBAL(uint8_t, 0x0082fd6c);
    const uint32_t arith = gp4::flags::sub8(gate, 0u);
    if (gate != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, arith);
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    GP4_GLOBAL(uint8_t, 0x0082fd6d) = 1u;
    gp4::call_regs(0x0054a78b, c);
    gp4::call_regs(0x0053c374, c);
    gp4::call_regs(0x0053c374, c);
    GP4_GLOBAL(uint8_t, 0x0082fd6d) = 0xffu;
    gp4::call_regs(0x0054a78b, c);
    *r = c;
}
GP4_IMPL(0x00533c13, FUN_00533c13, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=keyq_008245c0; gfields={0x0082fd6c:u8{=0,0,1}}")
