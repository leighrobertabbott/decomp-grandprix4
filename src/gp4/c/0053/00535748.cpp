#include <gp4/gp4.h>
#include <gp4/flags.h>

// Checks the text buffer at 0x007ab4cc: counts the leading characters that are digits, blanks (0x20) or commas
// (0x2c), up to the first other character (al = that character, esi = just past it, ecx = the count). With
// no such character the message record 0x00828ebc is shown (esi = 0x00828ebc, 0x0053c8c8) and the routine
// returns with CF set; otherwise CF is clear. The other flags are those of `or ecx, ecx` or of the callee.
// FUNCTION: GP4 0x00535748
void __cdecl FUN_00535748(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t* text = GP4_ARRAY(const uint8_t, 0x007ab4cc);
    uint32_t count = 0u;
    uint32_t index = 0u;
    uint8_t ch;
    for (;;) {
        ch = text[index];
        index += 1u;
        const bool digit = ch >= 0x30u && ch <= 0x39u;
        if (digit || ch == 0x20u || ch == 0x2cu) {
            count += 1u;
            continue;
        }
        break;
    }
    c.eax = (c.eax & 0xffffff00u) | ch;
    c.ecx = count;
    c.esi = 0x007ab4ccu + index;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(count));
    if (count == 0u) {
        c.esi = 0x00828ebcu;
        gp4::call_regs(0x0053c8c8, c);
        c.eflags |= gp4::flags::CF;
    } else {
        c.eflags &= ~static_cast<uint32_t>(gp4::flags::CF);
    }

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x00535748, FUN_00535748, "regs(eax:u32, ebx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x007ab4cc*12/1:u8{=0x30,0x31,0x39,0x20,0x2c,0x41,0,0x2f,0x3a,0x7a}, 0x00828ec0:u32{=0xffffffff,0,1}, 0x00828ec8:u32[0..0x3ff], 0x00828ecc:u32[0..0x3ff], 0x00a562e9:u8{=0,1}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
