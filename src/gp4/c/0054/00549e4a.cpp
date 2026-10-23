#include <gp4/gp4.h>
#include <gp4/flags.h>

// Dirty-rectangle flush (pushal/popal wrapper). The rectangle held in 0x00823480..0x0082348c (ebx, eax, ebp, ecx:
// x0, y0, x1, y1) is inserted into the sorted band list by 0x00549db9 when the pending byte [0x00822273] is 0xff
// (and the byte is cleared); when [0x00822272] is 0xff the entry from [0x007a9460] / [0x007a9464] is prepared by
// 0x0053ee2d / 0x0053ee50, the pending byte is set again and the rectangle inserted again. The list is then split
// (0x00549f22) and merged (0x0054a057). With the back buffer locked (0x00505d50 returned a pointer) the empty
// per-band routine 0x0052cbc8 runs once per list node, 0x0053ee3a runs when [0x00822272] is 0xff and the surface is
// unlocked (0x00505da0). The pool is rebuilt (0x00549d81), the guard byte [0x00822274] is 0xff while the routine runs
// and 0 afterwards. popal restores every register; the flags are those 0x00549d81 leaves.
// FUNCTION: GP4 0x00549e4a
void __cdecl FUN_00549e4a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0054ba96, c);
    GP4_GLOBAL(uint8_t, 0x00822274) = 0xffu;

    const uint8_t pending = GP4_GLOBAL(uint8_t, 0x00822273);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(pending, 0xffu));
    if (pending == 0xffu) {
        c.ebx = GP4_GLOBAL(uint32_t, 0x00823480);
        c.eax = GP4_GLOBAL(uint32_t, 0x00823484);
        c.ebp = GP4_GLOBAL(uint32_t, 0x00823488);
        c.ecx = GP4_GLOBAL(uint32_t, 0x0082348c);
        gp4::call_regs(0x00549db9, c);
        GP4_GLOBAL(uint8_t, 0x00822273) = 0u;
    }

    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x00822272);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        c.ebx = GP4_GLOBAL(uint32_t, 0x007a9460);
        c.eax = GP4_GLOBAL(uint32_t, 0x007a9464);
        gp4::call_regs(0x0053ee2d, c);
        if ((c.eflags & gp4::flags::CF) == 0u) {
            gp4::call_regs(0x0053ee50, c);
            GP4_GLOBAL(uint8_t, 0x00822273) = 0xffu;
            c.ebx = GP4_GLOBAL(uint32_t, 0x00823480);
            c.eax = GP4_GLOBAL(uint32_t, 0x00823484);
            c.ebp = GP4_GLOBAL(uint32_t, 0x00823488);
            c.ecx = GP4_GLOBAL(uint32_t, 0x0082348c);
            gp4::call_regs(0x00549db9, c);
        }
    }

    gp4::call_regs(0x00549f22, c);
    gp4::call_regs(0x0054a057, c);

    const uint32_t locked = gp4::cdecl_<0x00505d50, uint32_t>();
    c.eax = locked;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(locked));
    if (locked != 0u) {
        uint32_t node = GP4_GLOBAL(uint32_t, 0x00831d81);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(node));
        while (node != 0u) {
            gp4::cdecl_<0x0052cbc8, void>();
            node = GP4_FIELD(uint32_t, node, 0);
        }
        const uint8_t again = GP4_GLOBAL(uint8_t, 0x00822272);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(again, 0xffu));
        if (again == 0xffu) {
            gp4::call_regs(0x0053ee3a, c);
        }
        gp4::cdecl_<0x00505da0, int>();
    }

    gp4::call_regs(0x00549d81, c);
    gp4::call_regs(0x0054bad2, c);
    GP4_GLOBAL(uint8_t, 0x00822274) = 0u;

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00549e4a, FUN_00549e4a, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=split_00549f22+pool_00549db9; gfields={0x00a6e204:ptr[16]:com=IDirect3DSurface8, 0x00b1c8c8:u32{=0,1}, 0x00822272:u8{=0,0xff,0xff}, 0x00822273:u8{=0,0xff}, 0x00831d7d:u32{=0,1,2,16,0x7f}, 0x00823480:u32{=0,8,16}, 0x00823484:u32{=0,1,2}, 0x00823488:u32{=16,24,40}, 0x0082348c:u32{=4,6,8}}")
