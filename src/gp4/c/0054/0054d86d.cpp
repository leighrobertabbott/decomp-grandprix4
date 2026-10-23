#include <gp4/gp4.h>
#include <gp4/flags.h>

// Number reference (padded variant): skips the run of digits at esi (0x0054d834, which always leaves eax = 0),
// steps esi past the terminator byte, loads the dword at index eax * 4 of the table whose base is the pointer
// [0x00833f1c] (so entry 0) and writes its unsigned decimal digits to the cursor edi (0x0054dacb). Registers
// and flags are those the digit writer leaves.
// FUNCTION: GP4 0x0054d86d
void __cdecl FUN_0054d86d(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054d834, c);
    c.esi += 1u;
    const uint32_t offset = c.eax << 2;
    c.eax = GP4_FIELD(uint32_t, offset + GP4_GLOBAL(uint32_t, 0x00833f1c), 0);
    gp4::call_regs(0x0054dacb, c);
    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0054d86d, FUN_0054d86d, "regs(esi:ptr[0x40]:u8{=0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x00,0x20,0x2f,0x3a,0x41}, edi:ptr[0x40]:bytes) -> (eax, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00833f1c:ptr[0x40]:bytes}")
