#include <gp4/gp4.h>
#include <gp4/flags.h>

// Input handler of a menu text item (esi = the item), keyed by the command in edx. Command 2 (select) refreshes the
// menu (0x0053d4f9, esi preserved), resets the fill colour (0x00531af4, eax = 0) and sets the draw colour (0x0054cc96,
// eax = 0x7fff), then draws the item's text through 0x005338ec with the item's rectangle (words +4/+6/+8/+0xa in
// ebx/eax/ebp/ecx), dh = byte +0x26 and edi = the dword +0xe, after clearing bit 1 of the byte [0x0082fd6a]; the
// item flag byte +0x1f then loses bit 7 and gains bit 6. Commands 5 and 6 clear the dword [0x0082fd88]; command 1
// and the others do nothing. edx comes back 0; the other registers and the flags are what the last callee, the
// final `or` on the item byte or the compares of the command leave.
// FUNCTION: GP4 0x0053943c
void __cdecl FUN_0053943c(gp4::Regs* r) {
    const uint32_t command = r->edx;
    const uint32_t item = r->esi;
    uint32_t arith;

    if (command == 1u) {
        arith = gp4::flags::sub32(command, 1u);
    } else if (command == 2u) {
        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.st_xin_mask = 0;
        c.st_xout_mask = 0;

        gp4::call_regs(0x0053d4f9, c);
        c.esi = item;

        c.eax = 0u;
        gp4::call_regs(0x00531af4, c);
        c.eax = 0x7fffu;
        gp4::call_regs(0x0054cc96, c);

        c.ebx = GP4_FIELD(uint16_t, item, 4);
        c.eax = GP4_FIELD(uint16_t, item, 6);
        c.ebp = GP4_FIELD(uint16_t, item, 8);
        c.ecx = GP4_FIELD(uint16_t, item, 0xa);
        c.edx = (c.edx & 0xffff00ffu) | (static_cast<uint32_t>(GP4_FIELD(uint8_t, item, 0x26)) << 8);
        c.edi = GP4_FIELD(uint32_t, item, 0xe);
        GP4_GLOBAL(uint8_t, 0x0082fd6a) = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0082fd6a) & 0xfdu);
        gp4::call_regs(0x005338ec, c);
        c.esi = item;

        const uint8_t cleared = static_cast<uint8_t>(GP4_FIELD(uint8_t, item, 0x1f) & 0x7fu);
        const uint8_t marked = static_cast<uint8_t>(cleared | 0x40u);
        GP4_FIELD(uint8_t, item, 0x1f) = marked;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(marked));

        c.edx = 0u;
        *r = c;
        return;
    } else if (command == 5u) {
        arith = gp4::flags::sub32(command, 5u);
        GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
    } else if (command == 6u) {
        arith = gp4::flags::sub32(command, 6u);
        GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
    } else {
        arith = gp4::flags::sub32(command, 6u);
    }

    r->edx = 0u;
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x0053943c, FUN_0053943c, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32{=2,2,2,2,0,1,3,4,5,6,7}, ebp:u32, edi:u32, esi:ptr[0x40]:{4:u16, 6:u16, 8:u16, 0xa:u16, 0xc:u8, 0xe:ptr[0x120]:bytes, 0x1f:u8, 0x26:u8[1..255]}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=mlist_0053d23c+mode_007aafd3+anim_005282fb+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+list_00549db9+pool_00549db9+menu_0084300a+state_0053d9a6+span_00533dc5+font_005339ed+chars_00828108+keys_00533ae7+surf_0054a12a; gfields={0x0082fd6a:u8, 0x0081e4fc:u8{=1}}; emu=skip:win32 PeekMessageA")
