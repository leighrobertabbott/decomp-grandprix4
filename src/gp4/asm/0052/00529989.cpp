#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws a fixed line of menu text. esi points at a record whose words +4/+6/+8/+10 become
// ebx/eax/ebp/ecx for the sorted-pool insert 0x00549db9; the word eax is range-checked and stored as the
// text cursor y by 0x0054cbd1, 0x0054cc96 sets the text colour (eax = 0x7fff) and then string ids are
// drawn through the text output 0x0054d211 (id -> pointer by 0x0054d1ad, cursor x advance by the
// 0x0054d6f9 / 0x0054cc0a pairs): 0x1d5, [0x0081d1dc] + 0xa8d, a cursor step of 0x12, [0x0081d1e0] + 0x1ad,
// 0x1d6, [0x007ad894] + 0xa9e, a cursor step of 0x12, the byte [0x0081d1d4] + 0x1ad and 0x1d7. Every
// callee hands its registers and flags to the next one, so they come back as the last call left them.
// FUNCTION: GP4 0x00529989
void __cdecl FUN_00529989(gp4::Regs* r) {
    uint8_t* record = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->esi));
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 10);

    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x0054cbd1, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    c.esi = 0x1d5u;
    gp4::call_regs(0x0054d1a2, c);
    c.esi = GP4_GLOBAL(uint32_t, 0x0081d1dc) + 0xa8du;
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d6f9, c);
    gp4::call_regs(0x0054d211, c);

    c.ebx = 0u;
    c.eax = 0x12u;
    gp4::call_regs(0x0054cc0a, c);
    c.esi = GP4_GLOBAL(uint32_t, 0x0081d1e0) + 0x1adu;
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d6f9, c);
    gp4::call_regs(0x0054d211, c);

    c.esi = 0x1d6u;
    gp4::call_regs(0x0054d1a2, c);
    c.esi = GP4_GLOBAL(uint32_t, 0x007ad894) + 0xa9eu;
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d6f9, c);
    gp4::call_regs(0x0054d211, c);

    c.ebx = 0u;
    c.eax = 0x12u;
    gp4::call_regs(0x0054cc0a, c);
    c.esi = static_cast<uint32_t>(GP4_GLOBAL(uint8_t, 0x0081d1d4)) + 0x1adu;
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d6f9, c);
    gp4::call_regs(0x0054d211, c);

    c.esi = 0x1d7u;
    gp4::call_regs(0x0054d1a2, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00529989, FUN_00529989, "regs(esi:ptr[0x40]:bytes, edx:u32) -> (eax, ebx, ecx, ebp, esi, cf, pf, af, zf, sf, of); globals=layout=textout_0054d211+list_00549db9; gfields={0x00822244:u32, 0x00822248:i32{=0,1,0x100,0x7fff,0x8000,0x10000}, 0x0081d1dc:u32{=0,1,2}, 0x0081d1e0:u32{=0,1,2}, 0x007ad894:u32{=0,1}, 0x0081d1d4:u8{=0,1,2}, 0x00835efa*43/4:ptr[0x40]:u8{=0,0x20,0x41,0x42}, 0x0083827a*19/4:ptr[0x40]:u8{=0,0x20,0x41,0x42}}")
