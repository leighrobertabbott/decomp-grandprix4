#include <gp4/gp4.h>
#include <gp4/flags.h>

// Runs 0x0052dbc2 (ax = the selected key code, CF set when none). When it found one the word [0x007ab55a]
// takes ax, 0x0053e612 runs with eax = 4 and esi = 0x0084bc2a, and the mode byte [0x00824649] becomes 3.
// Registers and flags are whatever the routines leave (the key queue pop keeps the upper half of eax).
// FUNCTION: GP4 0x0052da20
void __cdecl FUN_0052da20(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    gp4::call_regs(0x0052dbc2, c);
    if (!(c.eflags & gp4::CF)) {
        GP4_GLOBAL(uint16_t, 0x007ab55a) = static_cast<uint16_t>(c.eax);
        c.esi = 0x0084bc2au;
        c.eax = 4u;
        gp4::call_regs(0x0053e612, c);
        GP4_GLOBAL(uint8_t, 0x00824649) = 3u;
    }
    *r = c;
}
GP4_IMPL(0x0052da20, FUN_0052da20, "regs(eax:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=keyq_008245c0; gfields={0x008245c8*64/2:u16{0x0400,0x0455,0x0457,0x2457,0x0600,0x0100}, 0x008246f6*4/2:u16{=0,0,0x0455}, 0x0084bc2a:nptr[0x28]:layout=lnode2_0053e612, 0x00836916*5/4:ptr[0x40]:u8{=0,0x14,0x20,0x41}, 0x00838886:ptr[0x40]:u8{=0,0x14,0x20,0x41}}")
