#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the title text of the current menu entry (`pushal ... popal`: every register comes back,
// only the flags of the last callee remain). Runs 0x005284fc and 0x005285f3; when the byte [0x0082fd5e]
// is set it runs 0x00531b3e, selects the colour index byte [entry + 0x10] (entry = dword [0x0082fd34])
// with 0x0054cb71 and the colour 0x7fff with 0x0054cc96, maps the text id dword [entry + 0x14] through
// the string table (0x0054d1ad) and, if the string is not empty, draws it at x = 0x42, y = 0x88
// (0x0054cb7e, 0x0054d211).
// FUNCTION: GP4 0x0053cda1
void __cdecl FUN_0053cda1(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    gp4::call_regs(0x005284fc, c);
    gp4::call_regs(0x005285f3, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x0082fd5e), 0u));
    if (GP4_GLOBAL(uint8_t, 0x0082fd5e) != 0u) {
        gp4::call_regs(0x00531b3e, c);
        const uint32_t entry = GP4_GLOBAL(uint32_t, 0x0082fd34);
        c.esi = entry;
        c.eax = GP4_FIELD(uint8_t, entry, 0x10);
        gp4::call_regs(0x0054cb71, c);
        c.eax = 0x7fffu;
        gp4::call_regs(0x0054cc96, c);
        c.esi = GP4_FIELD(uint32_t, GP4_GLOBAL(uint32_t, 0x0082fd34), 0x14);
        gp4::call_regs(0x0054d1ad, c);
        const uint32_t text = c.esi;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, text), 0u));
        if (GP4_GLOBAL(uint8_t, text) != 0u) {
            c.ebx = 0x88u;
            c.eax = 0x42u;
            gp4::call_regs(0x0054cb7e, c);
            gp4::call_regs(0x0054d211, c);
        }
    }
    // popal: registers back, flags from the last callee
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053cda1, FUN_0053cda1, "regs(ebx:u32, ecx:u32, edx:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=keys_0052848b+frames_008174f8+mode_007aafd3+flag_007ab020+cell_0053ae38+drv22_0052d402; gfields={0x0082fd5e:u8{=0,1}, 0x0082fd34:ptr[0x20]:{0x10:u8[0..15], 0x14:u32[0..7]}, 0x00835846*8/4:ptr[64]:u8{=0,0x20,0x41,0x42}}")
