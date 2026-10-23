#include <gp4/gp4.h>
#include <gp4/flags.h>

// Builds a status line in the text buffer at 0x00823100 and hands it to the text output 0x0054d211.
// esi points at a record whose words +4/+6/+8/+10 become ebx/eax/ebp/ecx for the sorted-pool insert
// 0x00549db9 (key eax). The line is: '(' (0x28), script 0x26a (word [0x007c2e9c] == 1) or 0x26b,
// then, for the low byte n of [0x007c2e9c]: script 0x26c when n == 0, otherwise min(n, [0x007c2e96])
// printed as a decimal number followed by script 0x26f (the number is 1) or 0x26e; then script 0x26d,
// the decimal [0x007c2e96], ')' (0x29) and a NUL. 0x00548ee3 is a pushal/popal routine: every register is
// restored and the flags are those 0x0054d211 leaves. The direction flag is clear (stosb moves up).
// FUNCTION: GP4 0x00548ee3
void __cdecl FUN_00548ee3(gp4::Regs* r) {
    uint8_t* record = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->esi));
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 10);

    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x00531b3d, c);
    gp4::call_regs(0x0054d70a, c);

    c.edi = 0x00823100u;
    c.eax = (c.eax & 0xffffff00u) | 0x28u;
    *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi)) = static_cast<uint8_t>(c.eax);
    c.edi += 1u;

    c.eax = GP4_GLOBAL(uint16_t, 0x007c2e9c);
    c.esi = (c.eax == 1u) ? 0x26au : 0x26bu;
    gp4::call_regs(0x0054d798, c);

    c.eax = GP4_GLOBAL(uint16_t, 0x007c2e9c) & 0xffu;
    if (c.eax == 0u) {
        c.esi = 0x26cu;
        gp4::call_regs(0x0054d798, c);
    } else {
        if (static_cast<uint16_t>(c.eax) > GP4_GLOBAL(uint16_t, 0x007c2e96)) {
            c.eax = (c.eax & 0xffff0000u) | GP4_GLOBAL(uint16_t, 0x007c2e96);
        }
        gp4::call_regs(0x0054dac1, c);
        c.esi = (c.eax == 1u) ? 0x26fu : 0x26eu;
        gp4::call_regs(0x0054d798, c);
    }

    c.esi = 0x26du;
    gp4::call_regs(0x0054d798, c);

    c.eax = GP4_GLOBAL(uint16_t, 0x007c2e96);
    gp4::call_regs(0x0054dac1, c);

    c.eax = (c.eax & 0xffffff00u) | 0x29u;
    *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi)) = static_cast<uint8_t>(c.eax);
    c.edi += 1u;
    c.eax = c.eax & 0xffffff00u;
    *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi)) = static_cast<uint8_t>(c.eax);
    c.edi += 1u;

    c.esi = 0x00823100u;
    gp4::call_regs(0x0054d6f9, c);
    gp4::call_regs(0x0054d211, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00548ee3, FUN_00548ee3, "regs(esi:ptr[0x40]:bytes) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9; gfields={0x007c2e9c:u16{=0,1,2,3,0x100,0x101,0x1ff}, 0x007c2e96:u16{=0,1,2,3,10}, 0x008361ee*6/4:ptr[0x40]:u8{=0,1,2,3,5,0x14,0x20,0x41,0x42}, 0x00822244:u32, 0x00833cc5:u32, 0x00833cc9:u32}")
