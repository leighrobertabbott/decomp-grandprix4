#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu handler for the event 2 (edx); any other event only leaves the flags of `cmp edx, 2`. Sibling of
// 0x0052c0f0 for the option byte [0x0081d60f]. Under pushal/popal it runs the item set-up 0x0052d617
// (esi = item), the empty 0x0052d66f, the redraw 0x0052d670 and 0x0052d6d0 (only their flags survive).
// Unless the byte [0x0081e4e7] is set it then reads the item's value through 0x00539944 (ebx = its cell): a
// zero value clears the byte [0x0081d60f]; otherwise that byte is saved in [0x00828234], 0x0052bf0f rebuilds
// the option mask with the byte as both key characters (dl = dh, ebx = 0xffff, eax = value - 1) and the
// page 0x005348df is opened with eax = value - 1; when that returns zero and the saved byte differs from the
// current one the byte [0x0081d60f] is restored (al = dl). Finally the screen refresh 0x0052bae5 runs and
// edx comes back 5.
// FUNCTION: GP4 0x0052bf5b
void __cdecl FUN_0052bf5b(gp4::Regs* r) {
    const uint32_t event = r->edx;
    if (event != 2u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(event, 2u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(event, 2u));

    {
        gp4::Regs t = c;
        gp4::call_regs(0x0052d617, t);
        gp4::cdecl_<0x0052d66f, void>();
        gp4::call_regs(0x0052d670, t);
        gp4::call_regs(0x0052d6d0, t);
        c.eflags = t.eflags;
    }

    const uint8_t busy = GP4_GLOBAL(uint8_t, 0x0081e4e7);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(busy, 0u));
    if (busy == 0u) {
        gp4::call_regs(0x00539944, c);
        const uint32_t value = c.eax;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(value));
        if (value == 0u) {
            GP4_GLOBAL(uint8_t, 0x0081d60f) = 0u;
        } else {
            const uint8_t key = GP4_GLOBAL(uint8_t, 0x0081d60f);
            GP4_GLOBAL(uint8_t, 0x00828234) = key;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(value, c.eflags));
            c.eax = value - 1u;
            c.edx = (c.edx & 0xffff0000u) | (static_cast<uint32_t>(key) << 8) | key;
            c.ebx = 0xffffu;
            gp4::call_regs(0x0052bf0f, c);
            gp4::call_regs(0x005348df, c);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
            if (c.eax == 0u) {
                const uint8_t saved = GP4_GLOBAL(uint8_t, 0x00828234);
                c.edx = (c.edx & 0xffffff00u) | saved;
                const uint8_t current = GP4_GLOBAL(uint8_t, 0x0081d60f);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(saved, current));
                if (saved != current) {
                    c.eax = (c.eax & 0xffffff00u) | saved;
                    GP4_GLOBAL(uint8_t, 0x0081d60f) = saved;
                }
            }
        }
    }

    gp4::call_regs(0x0052bae5, c);
    c.edx = 5u;
    *r = c;
}
GP4_IMPL(0x0052bf5b, FUN_0052bf5b, "regs(edx:u32{=2,2,0,1,3}, ebx:ptr[8]:bytes, esi:ptr[0x40]:layout=mitem1_0052d5f8) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=menu_0052d5f8; emu=skip:win32 PeekMessageA")
