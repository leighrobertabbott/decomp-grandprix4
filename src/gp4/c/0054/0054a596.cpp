#include <gp4/gp4.h>
#include <gp4/flags.h>

// Shows the message record 0x008331c0 with the menu list refreshed around it: advances the 3-bit counter
// (0x0054ba6b), sets the byte 0x007ab1a0 to 0xff, raises the nesting byte [0x0082fd6c] and rebuilds the
// list mask (0x0054eb70), shows the record (esi = 0x008331c0, 0x0053c8c8), empties the key queue
// (0x0053c374), lowers the nesting byte and rebuilds the mask again. Returns with CF clear; registers and
// the other flags are what the callees leave.
// FUNCTION: GP4 0x0054a596
static inline uint32_t Inc8(uint32_t value, uint32_t flags) {
    return (gp4::flags::add8(value, 1u) & ~static_cast<uint32_t>(gp4::flags::CF)) | (flags & gp4::flags::CF);
}

static inline uint32_t Dec8(uint32_t value, uint32_t flags) {
    return (gp4::flags::sub8(value, 1u) & ~static_cast<uint32_t>(gp4::flags::CF)) | (flags & gp4::flags::CF);
}

void __cdecl FUN_0054a596(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0054ba6b, c);
    GP4_GLOBAL(uint8_t, 0x007ab1a0) = 0xffu;

    uint32_t nesting = GP4_GLOBAL(uint8_t, 0x0082fd6c);
    c.eflags = gp4::flags::merge(c.eflags, Inc8(nesting, c.eflags));
    GP4_GLOBAL(uint8_t, 0x0082fd6c) = static_cast<uint8_t>(nesting + 1u);
    gp4::call_regs(0x0054eb70, c);

    c.esi = 0x008331c0u;
    gp4::call_regs(0x0053c8c8, c);
    gp4::call_regs(0x0053c374, c);

    nesting = GP4_GLOBAL(uint8_t, 0x0082fd6c);
    c.eflags = gp4::flags::merge(c.eflags, Dec8(nesting, c.eflags));
    GP4_GLOBAL(uint8_t, 0x0082fd6c) = static_cast<uint8_t>(nesting - 1u);
    gp4::call_regs(0x0054eb70, c);

    c.eflags &= ~static_cast<uint32_t>(gp4::flags::CF);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x0054a596, FUN_0054a596, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+list_0054eaf7+links_0054eaf7+tail_0054eb10+keyq_008245c0; gfields={0x008331c4:u32{=0xffffffff,0,1}, 0x008331cc:u32[0..0x3ff], 0x008331d0:u32[0..0x3ff], 0x00a562e9:u8{=0,1}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
