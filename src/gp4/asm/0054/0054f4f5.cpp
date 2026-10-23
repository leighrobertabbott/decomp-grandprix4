#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item value handler selected by the command in edx (esi = the item, ebx = the cell it edits, the lower limit
// is the dword +0x26 and the upper limit the dword +0x2a of the item). Command 1 clears edx and does nothing else.
// Commands 2 and 3 read the cell (0x00539944), step it up by one, wrap it to the lower limit when it passes the upper
// one (signed compare) and store it back (0x00539a13); then they rebuild the text block (0x0054f54b), run 0x0053e626
// with eax = [0x007ad894] * 4 + [0x00838e94] + 0x27a, the page refreshes 0x00527f81 and 0x0053cd0f, and post the
// redraw message with 0x00549d12. Other commands only leave the flags of `cmp edx, 3`. The registers and flags are
// what the last callee on the path leaves.
// FUNCTION: GP4 0x0054f4f5
void __cdecl FUN_0054f4f5(gp4::Regs* r) {
    const uint32_t command = r->edx;
    const uint32_t item = r->esi;

    if (command == 1u) {
        r->edx = 0u;
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(command, 1u));
        return;
    }
    if (command != 2u && command != 3u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(command, 3u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(command, command == 2u ? 2u : 3u));
    gp4::call_regs(0x00539944, c);
    const uint32_t stepped = c.eax + 1u;
    const uint32_t limit = GP4_FIELD(uint32_t, item, 0x2a);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(stepped, limit));
    c.eax = stepped;
    if (static_cast<int32_t>(stepped) > static_cast<int32_t>(limit)) {
        c.eax = GP4_FIELD(uint32_t, item, 0x26);
    }
    gp4::call_regs(0x00539a13, c);
    gp4::call_regs(0x0054f54b, c);

    const uint32_t scaled = GP4_GLOBAL(uint32_t, 0x007ad894) << 2;
    const uint32_t base = scaled + GP4_GLOBAL(uint32_t, 0x00838e94);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(base, 0x27au));
    c.eax = base + 0x27au;
    gp4::call_regs(0x0053e626, c);
    gp4::call_regs(0x00527f81, c);
    gp4::call_regs(0x0053cd0f, c);
    gp4::call_regs(0x00549d12, c);

    c.edx = 0u;
    *r = c;
}
GP4_IMPL(0x0054f4f5, FUN_0054f4f5, "regs(eax:u32, ebx:ptr[8]:layout=cell_005292c0, edx:u32{=1,2,3,2,3,0,4}, edi:ptr[8]:bytes, esi:ptr[0x40]:{0xd:u8{0,0,0,1,2,3,0x80,0x41}, 0x26:u32{0,0,1,2,0x10,0x20}, 0x2a:u32{0,1,2,3,0x10,0x31,0x100,0xffffffff}}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=surfcopy_00549d55+frame_0082fd70+slots_005388ed+cells_00527eae+slot8_005388ba+anim_0052822a+list_00549db9+pool_00549db9; gfields={0x007ad894:u32[0..20], 0x00838e94:u32[0..90]}; emu=skip:win32 PeekMessageA")
