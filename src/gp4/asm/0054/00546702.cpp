#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws one scaled GDI line segment: the start is (eax * [0x00b1bf80], ebx * [0x00b1bf40] / 0x50) and the end
// is (the same x, (ebx + ecx) * [0x00b1bf40] / 0x50), a vertical bar of height ecx. Both y values are divided
// signed by 0x50 and all products keep the low 32 bits. It calls the stdcall MoveToEx wrapper 0x005085e0 (y, x)
// inside an inner pushal/popal, then the stdcall LineTo wrapper 0x00508610 (y + height, x) with the live
// registers (eax = x, ebx = y, ecx = end y, edx = the second remainder, esi = 0x50). The outer popal restores
// every register; the flags are those the LineTo wrapper leaves.
// FUNCTION: GP4 0x00546702
void __cdecl FUN_00546702(gp4::Regs* r) {
    const uint32_t eax = r->eax;
    const uint32_t ebx = r->ebx;
    const uint32_t ecx = r->ecx;

    const uint32_t xStart = eax * GP4_GLOBAL(uint32_t, 0x00b1bf80);
    const int32_t yStartScaled = static_cast<int32_t>(ebx * GP4_GLOBAL(uint32_t, 0x00b1bf40));
    int32_t remainder;
    const int32_t yStart = gp4::idiv64(static_cast<int64_t>(yStartScaled), 0x50, &remainder);
    const int32_t yEndScaled = static_cast<int32_t>((ecx + ebx) * GP4_GLOBAL(uint32_t, 0x00b1bf40));
    const int32_t yEnd = gp4::idiv64(static_cast<int64_t>(yEndScaled), 0x50, &remainder);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eax = xStart;
    c.ebx = static_cast<uint32_t>(yStart);
    c.ecx = static_cast<uint32_t>(yEnd);
    c.edx = static_cast<uint32_t>(remainder);
    c.esi = 0x50u;
    const uint32_t moveTo[2] = {static_cast<uint32_t>(yStart), xStart};
    gp4::call_regs_stdcall(0x005085e0, c, moveTo);

    c.eax = xStart;
    c.ebx = static_cast<uint32_t>(yStart);
    c.ecx = static_cast<uint32_t>(yEnd);
    c.edx = static_cast<uint32_t>(remainder);
    c.esi = 0x50u;
    const uint32_t lineTo[2] = {static_cast<uint32_t>(yEnd), xStart};
    gp4::call_regs_stdcall(0x00508610, c, lineTo);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00546702, FUN_00546702, "regs(eax:i32, ebx:i32, ecx:i32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=gdi_007ab53c")
