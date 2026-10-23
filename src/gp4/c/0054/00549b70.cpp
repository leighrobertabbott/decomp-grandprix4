#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the grid lines of a chart when the byte [0x00831558] is set (otherwise only the flags of its compare
// remain). First the GDI object [0x00b1bf7c] is selected (0x00546654). Then 22 lines for the indices 0..0x15:
// each takes the scaled position of the index (0x00549cfb), and the rescaled ends 0 and the word [0x007c2e96]
// (0x00549cb5), and is drawn by 0x005466af with (rescaled 0, position, rescaled word). Then one line for each
// index 0..[0x007c2e96] (16-bit compare, unsigned): the rescaled index (0x00549cb5), the scaled positions 0x15
// and 0 (0x00549cfb) drawn by 0x00546690 with (rescaled index, position 0, position 0x15). One register file is
// threaded through every call, so eax, ebx, ecx, edx and the flags come back as the last callees leave them.
// FUNCTION: GP4 0x00549b70
void __cdecl FUN_00549b70(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t enabled = GP4_GLOBAL(uint8_t, 0x00831558);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(enabled, 0u));       // cmp byte [0x831558], 0
    if (enabled == 0u) {
        r->eflags = c.eflags;
        return;
    }

    const uint32_t object[1] = {GP4_GLOBAL(uint32_t, 0x00b1bf7c)};
    gp4::call_regs_stdcall(0x00546654, c, object);

    uint32_t index = 0u;
    do {
        c.eax = index;
        gp4::call_regs(0x00549cfb, c);
        c.ebx = GP4_GLOBAL(uint16_t, 0x007c2e96);
        gp4::call_regs(0x00549cb5, c);
        c.ecx = c.ebx;
        c.ebx = 0u;
        gp4::call_regs(0x00549cb5, c);
        const uint32_t line[3] = {c.ebx, c.eax, c.ecx};
        gp4::call_regs_stdcall(0x005466af, c, line);
        index += 1u;
        c.eax = index;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(index, 0x16u));   // cmp eax, 0x16
    } while (index != 0x16u);

    c.ebx = 0u;
    do {
        const uint32_t column = c.ebx;
        gp4::call_regs(0x00549cb5, c);
        c.eax = 0x15u;
        gp4::call_regs(0x00549cfb, c);
        c.ecx = c.eax;
        c.eax = 0u;
        gp4::call_regs(0x00549cfb, c);
        const uint32_t line[3] = {c.ebx, c.eax, c.ecx};
        gp4::call_regs_stdcall(0x00546690, c, line);
        c.ebx = column + 1u;
        c.eflags = gp4::flags::merge(
            c.eflags, gp4::flags::sub16(c.ebx & 0xffffu, GP4_GLOBAL(uint16_t, 0x007c2e96)));   // cmp bx, [0x7c2e96]
    } while ((c.ebx & 0xffffu) <= static_cast<uint32_t>(GP4_GLOBAL(uint16_t, 0x007c2e96)));

    *r = c;
}
GP4_IMPL(0x00549b70, FUN_00549b70, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32) -> (eax, ebx, ecx, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=gdi_007ab53c; gfields={0x00831558:u8{=0,1,1,1}, 0x00b1bf40:u32{=0x50,0x40,0x80,1,0x100}, 0x00b1bf80:u32{=1,2,3,0x10,0x20,0x35}, 0x007c2e96:u16{=0,1,2,5,10,22,24}}")
