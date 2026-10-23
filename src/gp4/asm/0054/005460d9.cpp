#include <gp4/gp4.h>
#include <gp4/flags.h>

// One helper per arm so the compiler keeps both call addresses as written.
static __declspec(noinline) void DrawWithGdi(gp4::Regs& c, const uint32_t (&args)[3]) {
    gp4::call_regs_stdcall(0x00508470, c, args);
}
static __declspec(noinline) void DrawIntoBuffer(gp4::Regs& c, const uint32_t (&args)[3]) {
    gp4::call_regs_stdcall(0x005465bb, c, args);
}

// Text-script handler with a big-endian 16-bit parameter (esi points at the opcode byte): `inc esi`, the word at
// esi is byte-swapped (xchg al, ah) and passed to 0x005462cb (scales it into the cursor pair at 0x831560), the
// cursor moves past the word and the string at esi is drawn at the pair (x = [0x831560], y = [0x831564]) inside a
// pushal/popal: through GDI TextOutA (0x00508470, stdcall x, y, text) when the byte [0x007ab53c] is zero, else into
// the text buffer (0x005465bb, right-aligned). 0x00546154 then skips the cursor over the drawn run of bytes
// >= 0x14. Registers and flags are whatever the last call leaves.
// FUNCTION: GP4 0x005460d9
void __cdecl FUN_005460d9(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t before = r->esi;
    c.esi = before + 1u;
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::inc32(before, r->eflags));
    const uint32_t raw = GP4_FIELD(uint16_t, c.esi, 0);
    c.eax = ((raw & 0xffu) << 8) | (raw >> 8);
    const uint32_t scale[1] = {c.eax};
    gp4::call_regs_stdcall(0x005462cb, c, scale);

    const uint32_t cursor = c.esi;
    c.esi = cursor + 2u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(cursor, 2u));

    // pushal ... popal: only the flags of the drawer survive
    gp4::Regs d = c;
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007ab53c);
    d.eflags = gp4::flags::merge(d.eflags, gp4::flags::sub8(mode, 0u));
    const uint32_t draw[3] = {GP4_GLOBAL(uint32_t, 0x00831560), GP4_GLOBAL(uint32_t, 0x00831564), d.esi};
    if (mode == 0u) {
        DrawWithGdi(d, draw);
    } else {
        DrawIntoBuffer(d, draw);
    }
    c.eflags = d.eflags;

    gp4::call_regs(0x00546154, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x005460d9, FUN_005460d9, "regs(esi:ptr[0x200]:{*bytes, 1:u8{=0}, 2:u8[0..0x40]}) -> (eax, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=cursor_00545f09+surf_0054654a; emu=skip:win32 TextOutA; gfields={0x007ab53c:u8{=0,1,0xff}}")
