#include <gp4/gp4.h>
#include <gp4/flags.h>

// Message handler keyed by edx (the other direction of 0x0054f31b / 0x0054f34e, followed by a full screen
// redraw). Codes 2 and 3 step a counter stored in the field [ebx] (read and written at the width the esi
// record's byte +0xd selects, by 0x00539944 / 0x00539a13) down: it becomes value - 1, or the dword at esi+0x2a
// when that is below the dword at esi+0x26 (signed). Then the (register preserving) refresh 0x0054f54b runs,
// 0x0053e626 gets eax = [0x007ad894] * 4 + [0x00838e94] + 0x27a, and the redraw chain 0x00527f81, 0x0053cd0f,
// 0x00549d12 follows; registers and flags thread through every callee, edx ends as 0 and the flags are the
// last callee's. Code 1 only clears edx; any other code leaves everything alone. The flags of those two exits
// are the `cmp edx, 1` / `cmp edx, 3` that decided them.
// FUNCTION: GP4 0x0054f381
void __cdecl FUN_0054f381(gp4::Regs* r) {
    const uint32_t code = r->edx;
    if (code == 1u) {
        r->edx = 0;
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(code, 1u));
        return;
    }
    if (code != 2u && code != 3u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(code, 3u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(code, (code == 2u) ? 2u : 3u));

    gp4::call_regs(0x00539944, c);
    const uint32_t value = c.eax;
    c.eax = value - 1u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(value, c.eflags));
    const uint32_t lower = GP4_FIELD(uint32_t, c.esi, 0x26);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, lower));
    if (static_cast<int32_t>(c.eax) < static_cast<int32_t>(lower)) {
        c.eax = GP4_FIELD(uint32_t, c.esi, 0x2a);
    }
    gp4::call_regs(0x00539a13, c);
    gp4::call_regs(0x0054f54b, c);

    const uint32_t scaled = GP4_GLOBAL(uint32_t, 0x007ad894) << 2;
    const uint32_t sum = scaled + GP4_GLOBAL(uint32_t, 0x00838e94);
    c.eax = sum + 0x27au;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(sum, 0x27au));
    gp4::call_regs(0x0053e626, c);
    gp4::call_regs(0x00527f81, c);
    gp4::call_regs(0x0053cd0f, c);
    gp4::call_regs(0x00549d12, c);

    c.edx = 0u;
    *r = c;
}
GP4_IMPL(0x0054f381, FUN_0054f381, "regs(eax:u32, edx:u32{2,3,1,0,4,5}, ebx:ptr[8]:u8{0,0,0,1,2}, esi:ptr[0x40]:u8{0,0,0,0,0,0,1,2,3,0x80}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=sel_00529bf5+surfcopy_00549d55+drv22_0052d402+cnt_0081d229+slots_005388ed+cells_00527eae+slot8_005388ba+anim_0052822a+list_00549db9+pool_00549db9; gfields={0x007ad894:u32[0..24], 0x00838e94:u32[0..60]}; cases=40; wall=3600; emu=skip:win32 PeekMessageA")
