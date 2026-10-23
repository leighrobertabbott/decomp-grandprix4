#include <gp4/gp4.h>
#include <gp4/flags.h>

// Control-binding caption (pushal/popal wrapper), edx = the binding record {+2 byte kind, +3 byte character, +4
// pointer to the key code word (null: unbound), +8 text id}. The cursor is placed with 0x0054cb7e (eax, ebx).
// Unbound (+4 null): colour 0x1f1f (0x0054cc96), the text id +8 is looked up (0x0054d1ad) and drawn at x = ebx + 0xf0
// (0x0054d707 / 0x0054d211), then the colour goes back to 0x7fff. Bound: the text id +8 is drawn at the old
// position (0x0054d1a2), the cursor x becomes ebx + 0xf0 (0x0054cbca) and the binding is written at 0x00823200 -
// the single character +3 when the kind byte +2 is nonzero, otherwise the key-combination name of the code word
// (0x0052dda1) unless the code is 0 - and drawn by 0x0054d211. popal restores every general register; the flags
// are those of the last flag writer / callee on each path.
// FUNCTION: GP4 0x0052dced
void __cdecl FUN_0052dced(gp4::Regs* r) {
    const uint32_t rec = r->edx;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0054cb7e, c);

    const uint32_t keyptr = GP4_FIELD(uint32_t, rec, 4);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(keyptr, 0u));
    if (keyptr == 0u) {
        c.eax = 7u;
        gp4::call_regs(0x0054cb71, c);
        c.eax = 0x1f1fu;
        gp4::call_regs(0x0054cc96, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 0xf0u));
        c.ebx += 0xf0u;
        c.esi = GP4_FIELD(uint32_t, rec, 8);
        gp4::call_regs(0x0054d1ad, c);
        gp4::call_regs(0x0054d707, c);
        gp4::call_regs(0x0054d211, c);
        c.eax = 1u;
        gp4::call_regs(0x0054cb71, c);
        c.eax = 0x7fffu;
        gp4::call_regs(0x0054cc96, c);
    } else {
        c.esi = GP4_FIELD(uint32_t, rec, 8);
        gp4::call_regs(0x0054d1a2, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 0xf0u));
        c.ebx += 0xf0u;
        gp4::call_regs(0x0054cbca, c);
        const uint8_t kind = GP4_FIELD(uint8_t, rec, 2);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(kind, 0u));
        uint8_t* buf = &GP4_GLOBAL(uint8_t, 0x00823200);
        if (kind != 0u) {
            const uint8_t ch = GP4_FIELD(uint8_t, rec, 3);
            c.eax = (c.eax & ~0xffu) | ch;
            c.edi = 0x00823200u;
            buf[0] = ch;
            buf[1] = 0u;
            c.esi = 0x00823200u;
            gp4::call_regs(0x0054d211, c);
        } else {
            const uint32_t code = GP4_FIELD(uint16_t, keyptr, 0);
            c.eax = code;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(code));
            if (code != 0u) {
                c.edi = 0x00823200u;
                gp4::call_regs(0x0052dda1, c);
                c.esi = 0x00823200u;
                gp4::call_regs(0x0054d211, c);
            }
        }
    }

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052dced, FUN_0052dced, "regs(eax:i32, ebx:u32, ecx:u32, edx:ptr[0x10]:{2:u8{=0,1}, 3:u8, 4:nptr[8]:{0:u16{=0,1,0x41,0x1b,0x4041,0x8041,0xc000,0xc020}}, 8:u32[0..7]}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+textout_0054d211")
