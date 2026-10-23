#include <gp4/gp4.h>
#include <gp4/flags.h>

// Lap-record caption of the menu item record in esi (words +4/+6/+8/+0xa = x, y, width, height), for the circuit
// [0x007ad894] (record circuit * 0xe8 of the table at 0x007ab760: name at +0, holder text at +0x18, time at +0x28,
// date at +0x2c). The flag byte is set to 1 (0x0054cb4a); the node (key y - 2) is queued in the sorted pool
// (0x00549db9) under pushal/popal, so only its flags remain; the text cursor goes to (x, y) (0x0054cb7e) and the
// name is drawn (0x0054d211, cursor x advancing by one per draw). The cursor x moves right by 0xa6 and the time of
// the record is formatted into 0x00823100 (0x0052ad47) and drawn; the cursor goes back by 0xa6 and down by 0xe;
// "(" followed by the holder text (script expansion 0x0054d7c0) and the script 0xc2 (0x0054d798) are drawn from
// 0x00823100, the cursor x moves right by 0xa6 again and the date (0x0052ae3a, a word; 0xffff means none) is
// drawn. The flag byte is reset to 0 and eax = 1 is passed to the empty routine 0x0054cb71.
// Registers and flags come back as the last callee leaves them (the flags are the date's).
// FUNCTION: GP4 0x0053baff
void __cdecl FUN_0053baff(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = (c.eax & ~0xffu) | 1u;
    gp4::call_regs(0x0054cb4a, c);

    const uint32_t item = c.esi;
    c.ebx = GP4_FIELD(uint16_t, item, 4);
    c.eax = GP4_FIELD(uint16_t, item, 6);
    c.ebp = GP4_FIELD(uint16_t, item, 8);
    c.ecx = GP4_FIELD(uint16_t, item, 0xa);
    {
        gp4::Regs queued = c;
        queued.eax = c.eax - 2u;
        queued.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 2u));
        gp4::call_regs(0x00549db9, queued);
        gp4::call_regs(0x0054a1d7, queued);
        c.eflags = queued.eflags;
    }
    GP4_GLOBAL(uint32_t, 0x00822288) = c.ebx;
    GP4_GLOBAL(uint32_t, 0x0082228c) = c.eax;
    gp4::call_regs(0x0054cb7e, c);

    const uint32_t record = GP4_GLOBAL(uint32_t, 0x007ad894) * 0xe8u + 0x007ab760u;
    GP4_GLOBAL(uint32_t, 0x008236a4) = record;
    c.esi = GP4_GLOBAL(uint32_t, 0x008236a4);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.esi, 0u));
    gp4::call_regs(0x0054d211, c);

    uint32_t cursorX = GP4_GLOBAL(uint32_t, 0x00822288);
    GP4_GLOBAL(uint32_t, 0x00822288) = cursorX + 0xa6u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(cursorX, 0xa6u));
    c.ebx = GP4_GLOBAL(uint32_t, 0x00822288);
    gp4::call_regs(0x0054cbca, c);

    c.esi = GP4_GLOBAL(uint32_t, 0x008236a4);
    c.eax = GP4_FIELD(uint32_t, c.esi, 0x28);
    gp4::call_regs(0x0052ad47, c);
    c.esi = 0x00823100u;
    gp4::call_regs(0x0054d211, c);

    cursorX = GP4_GLOBAL(uint32_t, 0x00822288);
    GP4_GLOBAL(uint32_t, 0x00822288) = cursorX - 0xa6u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(cursorX, 0xa6u));
    const uint32_t cursorY = GP4_GLOBAL(uint32_t, 0x0082228c);
    GP4_GLOBAL(uint32_t, 0x0082228c) = cursorY + 0xeu;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(cursorY, 0xeu));
    c.ebx = GP4_GLOBAL(uint32_t, 0x00822288);
    c.eax = GP4_GLOBAL(uint32_t, 0x0082228c);
    gp4::call_regs(0x0054cb7e, c);

    c.edi = 0x00823100u;
    GP4_FIELD(uint8_t, c.edi, 0) = 0x28u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.edi, c.eflags));
    c.edi += 1u;
    const uint32_t holder = GP4_GLOBAL(uint32_t, 0x008236a4);
    c.esi = holder + 0x18u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(holder, 0x18u));
    gp4::call_regs(0x0054d7c0, c);
    c.esi = 0xc2u;
    gp4::call_regs(0x0054d798, c);
    c.esi = 0x00823100u;
    gp4::call_regs(0x0054d211, c);

    cursorX = GP4_GLOBAL(uint32_t, 0x00822288);
    GP4_GLOBAL(uint32_t, 0x00822288) = cursorX + 0xa6u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(cursorX, 0xa6u));
    c.ebx = GP4_GLOBAL(uint32_t, 0x00822288);
    gp4::call_regs(0x0054cbca, c);

    c.esi = GP4_GLOBAL(uint32_t, 0x008236a4);
    c.eax = GP4_FIELD(uint16_t, c.esi, 0x2c);
    gp4::call_regs(0x0052ae3a, c);

    c.eax = c.eax & ~0xffu;
    gp4::call_regs(0x0054cb4a, c);
    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);
    *r = c;
}
GP4_IMPL(0x0053baff, FUN_0053baff, "regs(edx:u32, esi:ptr[0x20]:{4:u16[0..300], 6:u16[0..300], 8:u16[0..300], 0xa:u16[0..300]}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+script_all_00835846+script_0052ad37+list_00549db9+pool_00549db9+textout_0054d211+trk_007ad894; gfields={0x007ab788*17/0xe8:u32{=0,1,100,5000,12345,0x10000,0xffffff}, 0x007ab78c*17/0xe8:u16{=0xffff,0,1,100,5000,12345,20000}}")
