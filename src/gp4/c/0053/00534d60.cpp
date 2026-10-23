#include <gp4/gp4.h>
#include <gp4/flags.h>

// Redraws the menu list: the item chain flag walk 0x0053e4db (eax = 6, head 0x00852837), the
// next-selectable-item search 0x0053cc19, the second walk 0x0053e612 (eax = 7, same head), then
// [0x00828170] = -1; when every bit of the slot mask [0x00828164] is also set in [0x007ab0ec] the byte
// [0x00828168] is cleared. 0x00534871 (control check) runs and the (unaligned) counter [0x00828293] is
// incremented. eax is the masked value, ecx/edx/esi come from the item search (esi is reset to the head
// for the second walk); the flags are those of the final `add dword [0x00828293], 1`.
// FUNCTION: GP4 0x00534d60
void __cdecl FUN_00534d60(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = 6u;
    c.esi = 0x00852837u;
    gp4::call_regs(0x0053e4db, c);
    gp4::call_regs(0x0053cc19, c);
    c.esi = 0x00852837u;
    c.eax = 7u;
    gp4::call_regs(0x0053e612, c);

    GP4_GLOBAL(uint32_t, 0x00828170) = 0xffffffffu;
    const uint32_t wanted = GP4_GLOBAL(uint32_t, 0x00828164);
    const uint32_t masked = wanted & GP4_GLOBAL(uint32_t, 0x007ab0ec);
    c.eax = masked;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(masked, wanted));
    if (masked == wanted) {
        GP4_GLOBAL(uint8_t, 0x00828168) = 0u;
    }
    gp4::call_regs(0x00534871, c);

    const uint32_t before = GP4_GLOBAL(uint32_t, 0x00828293);
    GP4_GLOBAL(uint32_t, 0x00828293) = before + 1u;

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(before, 1u));
}
GP4_IMPL(0x00534d60, FUN_00534d60, "regs(edx:u32) -> (eax, ecx, edx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=menu_0084300a+sel_0053cc19+head_00852837+ctl_007ab548+mask_005345c1; gfields={0x00828164:u32{=0,1,3,0xff}, 0x007ab0ec:u32{=0,1,3,0xff,0xffffffff}}")
