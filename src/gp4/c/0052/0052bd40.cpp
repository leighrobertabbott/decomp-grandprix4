#include <gp4/gp4.h>
#include <gp4/flags.h>

// Runs the menu wait loop 0x0052bd4f unless the link byte [0x007aafd3] is 0xff; in that case only the
// flags of `cmp byte [0x7aafd3], 0xff` change. The loop polls the message pump through 0x0053c8c8, so
// most cases end in PeekMessageA. Registers and flags come back from the callee.
// FUNCTION: GP4 0x0052bd40
void __cdecl FUN_0052bd40(gp4::Regs* r) {
    const uint8_t link = GP4_GLOBAL(uint8_t, 0x007aafd3);
    if (link == 0xffu) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(link, 0xffu));
        return;
    }
    gp4::call_regs(0x0052bd4f, *r);
}
GP4_IMPL(0x0052bd40, FUN_0052bd40, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+captions_0052e131+presets_007ab5b4; gfields={0x007aafd3:u8{=0,0,0xff}, 0x00a562e9:u8{=0,1}, 0x00835846*0x410/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x007ab0f1:u8{=0,1,0xff}, 0x007a97a3:u8{=0,1,0xff}, 0x0081d696:u8{=0,1,0xff}, 0x007ad898:u32{=0,5}, 0x0081da23:u32{=0xffffffff,0,1}, 0x0081da37:u32{=0xffffffff,0,1}, 0x0081da2b:u32[0..0x3ff], 0x0081da3f:u32[0..0x3ff], 0x007ab0ec:u32{=0,0xfff,0x40,0x1000,0xffffffff}}; emu=skip:win32 PeekMessageA")
