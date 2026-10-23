#include <gp4/gp4.h>
#include <gp4/flags.h>

// Copies a received block into one of the buffers of the pointer table at 0x00824570. The byte count is
// [0x007a97ac] - 9; the destination is the dword [0x007a97b2] plus the table entry
// [0x00824570 + 4 * ((byte [0x007a97b1] & 0x1f) - 0x1a)]; the source is the data that follows at 0x007a97b6
// (`lodsd` takes the dword and leaves esi on it; `rep movsb` follows the direction flag). The count is then
// added to the dword at 0x00828e7c, 0x0054fdde and the 3-bit counter step 0x0054ba6b run, and `clc` clears the
// carry of the flags 0x0054ba6b leaves. eax, ebx, ecx, esi and edi come back as the original leaves them.
// FUNCTION: GP4 0x0054a74c
void __cdecl FUN_0054a74c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const bool backwards = (c.eflags & 0x400u) != 0u;
    const uint32_t step = backwards ? 0xffffffffu : 1u;
    const uint32_t step4 = backwards ? 0xfffffffcu : 4u;

    const uint32_t count = GP4_GLOBAL(uint32_t, 0x007a97ac) - 9u;
    c.ecx = count;

    uint32_t source = 0x007a97b2u;
    uint32_t offset = GP4_GLOBAL(uint32_t, 0x007a97b2);
    source += step4;

    uint32_t slot = (GP4_GLOBAL(uint8_t, 0x007a97b1) & 0x1fu) - 0x1au;
    slot = (slot << 2) + 0x00824570u;
    c.ebx = slot;
    c.eax = offset + GP4_GLOBAL(uint32_t, slot);

    uint32_t dest = c.eax;
    uint32_t left = count;
    while (left != 0u) {
        GP4_FIELD(uint8_t, dest, 0) = GP4_FIELD(uint8_t, source, 0);
        source += step;
        dest += step;
        left -= 1u;
    }
    c.ecx = 0u;
    c.esi = source;
    c.edi = dest;

    const uint32_t total = GP4_GLOBAL(uint32_t, 0x00828e7c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(total, count));
    GP4_GLOBAL(uint32_t, 0x00828e7c) = total + count;
    c.eax = count;
    c.esi = 0x00828e7cu;

    gp4::call_regs(0x0054fdde, c);
    gp4::call_regs(0x0054ba6b, c);

    c.eflags &= ~gp4::flags::CF;                                              // clc
    *r = c;
}
GP4_IMPL(0x0054a74c, FUN_0054a74c, "regs() -> (eax, ebx, ecx, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007a97ac:u32{=9,10,12,16,0x20,0x40}, 0x007a97b1:u8{=0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,0x3a,0xda}, 0x007a97b2:u32{=0,1,2,3,4,8,0x10}, 0x007a97b6*0x40/1:u8, 0x00824570*6/4:ptr[0x100]:bytes, 0x0083e69e:u32{=0}, 0x007aafd0:u8{=0,1,2,6,7,0xff}}")
