#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the colour-picker panel for the record esi (words +4, +6, +8, +0xa: origin x, origin y and the
// ebp/ecx extents handed to 0x00549db9). Everything runs between pushal and popal, so only the memory
// effects and the flags of the last flag writer remain. The chain, threading one register file:
// 0x00549db9, 0x00531b3d (its eax becomes the y origin [0x0081d1cc]; ebx is the x origin [0x0081d1c8]),
// the panel parts 0x0052a735, 0x0052a78d, 0x0052a7e7 and 0x0052a893, then the stdcall 0x005039a0
// (palette table 0x007a8eb0, the bytes [0x007a8ecf] and [0x007a8ed0] in the low byte of eax) inside its
// own pushal/popal, five swatches 0x0052a919 for the 6-byte entries at 0x007a8eb0 + 6 * k, and finally
// 0x0054cc96 with eax = 0x7fff, whose flags are the result.
// FUNCTION: GP4 0x0052a6c3
void __cdecl FUN_0052a6c3(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t rec = r->esi;
    c.ebx = GP4_FIELD(uint16_t, rec, 4);
    c.eax = GP4_FIELD(uint16_t, rec, 6);
    c.ebp = GP4_FIELD(uint16_t, rec, 8);
    c.ecx = GP4_FIELD(uint16_t, rec, 0xa);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x00531b3d, c);
    GP4_GLOBAL(uint32_t, 0x0081d1c8) = c.ebx;
    GP4_GLOBAL(uint32_t, 0x0081d1cc) = c.eax;
    gp4::call_regs(0x0052a735, c);
    gp4::call_regs(0x0052a78d, c);
    gp4::call_regs(0x0052a7e7, c);
    gp4::call_regs(0x0052a893, c);

    c.ebx = 0u;
    c.edi = 0x007a8eb0u;
    {
        const uint32_t high = c.eax & 0xffffff00u;
        const uint32_t args[3] = {c.edi, high | GP4_GLOBAL(uint8_t, 0x007a8ecf), high | GP4_GLOBAL(uint8_t, 0x007a8ed0)};
        gp4::Regs d = c;
        gp4::call_regs_stdcall(0x005039a0, d, args);
        c.eflags = d.eflags;
    }
    do {
        gp4::call_regs(0x0052a919, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.edi, 6u));
        c.edi += 6u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.ebx, c.eflags));
        c.ebx += 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.ebx, 5u));
    } while (c.ebx != 5u);

    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052a6c3, FUN_0052a6c3, "regs(esi:ptr[0x40]:bytes, edi:ptr[8]:bytes) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+slots_005388ed+cells_00527eae+slot8_005388ba+script_0054d798+textout_0054d211; gfields={0x00837be2*3/4:ptr[0x40]:u8{0x20,0x41,0x42,0}, 0x00837eba*5/4:ptr[0x40]:u8{0x20,0x41,0x42,0}, 0x00822248:i32, 0x00aa2d48:i32, 0x007a8eb0*32/1:u8{0,0,0,1,0x40,0x7f,0xff}, 0x0081cd90:u8{=0,1}}")
