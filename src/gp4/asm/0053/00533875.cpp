#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sibling of 0x0053380c (same prologue/epilogue, another character list): marks 0x0082fd44 busy (0xff),
// stores the byte at esi+0xc in 0x0082fd40, clears 0x0082fd46/47 and 0x00828107 and points 0x00828108 at the
// list 0x00826cdb. The dword at 0x008280f9 becomes 4 when the byte +0x52 of the record [0x00826d11] is 0xff
// and 0 otherwise (eax and ebx are saved and restored around this). Then 0x0053393b runs with the caller's
// registers and the flags of that compare, the busy marks are released (0x0082fd44 = 0, 0x0082fd46/47 and
// 0x00828107 = 0xff) and 0x0052e9a2 (register-preserving, leaves the flags) finishes. Registers come back
// from 0x0053393b, the flags from 0x0052e9a2.
// FUNCTION: GP4 0x00533875
void __cdecl FUN_00533875(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint8_t, 0x0082fd44) = 0xff;
    GP4_GLOBAL(uint32_t, 0x0082fd40) = GP4_FIELD(uint8_t, r->esi, 0x0c);
    GP4_GLOBAL(uint8_t, 0x0082fd46) = 0;
    GP4_GLOBAL(uint8_t, 0x0082fd47) = 0;
    GP4_GLOBAL(uint32_t, 0x00828108) = 0x00826cdb;
    GP4_GLOBAL(uint8_t, 0x00828107) = 0;

    const uint32_t record = GP4_GLOBAL(uint32_t, 0x00826d11);
    const uint32_t mark = GP4_FIELD(uint8_t, record, 0x52);
    GP4_GLOBAL(uint32_t, 0x008280f9) = (mark == 0xffu) ? 4u : 0u;
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(mark, 0xffu));

    gp4::call_regs(0x0053393b, c);

    GP4_GLOBAL(uint8_t, 0x0082fd44) = 0;
    GP4_GLOBAL(uint8_t, 0x0082fd46) = 0xff;
    GP4_GLOBAL(uint8_t, 0x0082fd47) = 0xff;
    GP4_GLOBAL(uint8_t, 0x00828107) = 0xff;

    gp4::call_regs(0x0052e9a2, c);
    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00533875, FUN_00533875, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32[0x100..0xffff], esi:ptr[0x40]:bytes, edi:ptr[0x120]:bytes, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=mode_007aafd3+anim_005282fb+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+list_00549db9+pool_00549db9+menu_0084300a+state_0053d9a6+span_00533dc5+font_005339ed+keys_00533ae7+lower_00833e18+name_0082471a; gfields={0x0082471a:u32{=0x2e6e6f63,0x2e787561,0x2e4e4f43,0x2e6e7270,0x316d6f63,0x2e6e7250,0x2e6e6f63,0x006e6f63}, 0x0082471e:u8{=0x2e}, 0x00826d11:ptr[0x60]:{0x52:u8{=0,0xff,3}}}; emu=skip:win32 GetFileTime+PeekMessageA")
