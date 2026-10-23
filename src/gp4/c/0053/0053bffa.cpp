#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws one menu item label: the text is entry ([0x007ad894] + 0xa7c) of the string table (0x0054d1ad),
// expanded into the buffer 0x00823100 by the script expander 0x0054d7c0, and drawn for the item record at
// esi (its own value, restored before the call) by 0x0053bf57 with edx = the buffer. pushal/popal restore
// every register; the flags are those 0x0053bf57 leaves.
// FUNCTION: GP4 0x0053bffa
void __cdecl FUN_0053bffa(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eax = GP4_GLOBAL(uint32_t, 0x007ad894) + 0xa7cu;
    c.esi = c.eax;
    gp4::call_regs(0x0054d1ad, c);
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, c);
    c.esi = r->esi;
    c.edx = 0x00823100u;
    gp4::call_regs(0x0053bf57, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053bffa, FUN_0053bffa, "regs(ebx:u32, ecx:u32, edx:u32, esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16,0xc:u8{=0,1,2},0x1f:u8{=0,0x10,0x20,0x30,0x80,0x90,0xa0,0xb0}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=items_0054d7c0+list_00549db9+pool_00549db9+textout_0054d211; gfields={0x007ad894:i32[-2684..-2677], 0x00835846*8/4:ptr[0x40]:u8{0,0,1,2,3,4,5,0x13,0x14,0x30,0x31,0x41,0x42}, 0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
