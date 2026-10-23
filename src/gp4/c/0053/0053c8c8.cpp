#include <gp4/gp4.h>
#include <gp4/flags.h>

// Screen runner with a message-box variant. While the byte [0x00a562e9] is zero the record at esi is
// shown as a message box by 0x00536920: eax = [esi + 4], edi = [esi + 0xc] and esi = [esi + 0x10]
// (text ids), and the result of the box is returned in eax. Otherwise it runs like 0x0053c8af with
// the record kind 5: pushes the record (0x0054faff, al = 5), runs the screen loop 0x0053d350, pops
// the record (0x0054fb87) and returns the byte [0x0081e4f8] zero-extended in eax. Registers and
// flags thread through the callees.
// FUNCTION: GP4 0x0053c8c8
void __cdecl FUN_0053c8c8(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x00a562e9);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(mode));
    if (mode == 0u) {
        const uint32_t record = r->esi;
        c.eax = GP4_FIELD(uint32_t, record, 0x04);
        c.edi = GP4_FIELD(uint32_t, record, 0x0c);
        c.esi = GP4_FIELD(uint32_t, record, 0x10);
        gp4::call_regs(0x00536920, c);
    } else {
        c.eax = (c.eax & 0xffffff00u) | 5u;
        gp4::call_regs(0x0054faff, c);
        gp4::call_regs(0x0053d350, c);
        gp4::call_regs(0x0054fb87, c);
        c.eax = GP4_GLOBAL(uint8_t, 0x0081e4f8);
    }
    *r = c;
}
GP4_IMPL(0x0053c8c8, FUN_0053c8c8, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:ptr[0x20]:{4:u32{=0xffffffff,0,1}, 0xc:u32[0..0x3ff], 0x10:u32[0..0x3ff]}, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x00a562e9:u8{=0,1}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
