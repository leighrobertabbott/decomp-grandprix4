#include <gp4/gp4.h>
#include <gp4/flags.h>

// When the byte 0x0083e55c (the depth of the 0x28-byte record stack at 0x0083e55e) is nonzero:
// al = kind byte of the top record (edi = its address), dl = 1, esi = its operand dword (+4), runs the
// kind dispatcher 0x0054fc6f and then the stack redraw 0x0054fbfb. Registers and flags come back as the
// last callee leaves them; with an empty stack only the flags of `cmp byte [0x83e55c], 0` change.
// FUNCTION: GP4 0x0054ff55
void __cdecl FUN_0054ff55(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint32_t n = GP4_GLOBAL(uint8_t, 0x0083e55c);
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(n, 0u));
    if (n != 0u) {
        const uint32_t offset = (n - 1u) * 0x28u;
        const uint32_t record = offset + 0x0083e55eu;
        c.edi = record;
        c.eax = (record & 0xffffff00u) | GP4_GLOBAL(uint8_t, record);
        c.edx = (r->edx & 0xffffff00u) | 1u;
        c.esi = GP4_FIELD(uint32_t, record, 4);
        c.eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(offset, 0x0083e55eu));
        gp4::call_regs(0x0054fc6f, c);
        gp4::call_regs(0x0054fbfb, c);
    }
    *r = c;
}
GP4_IMPL(0x0054ff55, FUN_0054ff55, "regs(eax:u32, edx:u32, esi:ptr[0x10]:bytes, edi:ptr[8]:bytes) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+case_0054fd4d+list_00549db9+tbl_0054fbfb; wall=3600")
