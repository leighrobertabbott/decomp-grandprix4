#include <gp4/gp4.h>
#include <gp4/flags.h>

// Start-up log lines. Each is built in the buffer 0x00823100 with the expander 0x0054d7c0, closed with
// CR LF NUL and passed to the log writer 0x005373bf (esi = the buffer):
//   "Command line: " followed by the command-line text at 0x0081d390,
//   "Processor: " followed by the number [0x0081e5c0] (formatter 0x0054642c, bh = 0).
// Each half is a `pushal ... popal` pair, so every register is restored; the second half loads eax
// with [0x0081e5c0] before its pushal and so eax comes back as that dword. The flags are those the
// last log write leaves.
// FUNCTION: GP4 0x0054bf31
void __cdecl FUN_0054bf31(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    c.eax = 0x0081d390u;
    c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x0083390a)));
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, c);
    c.esi = 0x0081d390u;
    gp4::call_regs(0x0054d7c0, c);
    GP4_FIELD(uint8_t, c.edi, 0) = 0x0du;
    GP4_FIELD(uint8_t, c.edi, 1) = 0x0au;
    GP4_FIELD(uint8_t, c.edi, 2) = 0u;
    c.esi = 0x00823100u;
    gp4::call_regs(0x005373bf, c);

    // popal: the registers come back as they were at the first pushal (the state `c` had before the
    // calls is `*r` with eax = 0x0081d390); only the flags survive.
    gp4::Regs d = *r;
    d.st_in = 0;
    d.st_out = 0;
    d.eflags = c.eflags;
    d.eax = GP4_GLOBAL(uint32_t, 0x0081e5c0);
    const uint32_t number = d.eax;

    d.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x0083391c)));
    d.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, d);
    d.eax = number;
    d.ebx = d.ebx & 0xffff00ffu;
    gp4::call_regs(0x0054642c, d);
    GP4_FIELD(uint8_t, d.edi, 0) = 0x0du;
    GP4_FIELD(uint8_t, d.edi, 1) = 0x0au;
    GP4_FIELD(uint8_t, d.edi, 2) = 0u;
    d.esi = 0x00823100u;
    gp4::call_regs(0x005373bf, d);

    r->eax = number;
    r->eflags = gp4::flags::merge(r->eflags, d.eflags);
}
GP4_IMPL(0x0054bf31, FUN_0054bf31, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, cf, pf, af, zf, sf, of); globals=layout=items_0054d7c0; gfields={0x0081d390*48/1:u8{=0,0,0,0x41,0x61,0x20,0x30,0x39,1,2,5,0x13}, 0x0081e5c0:u32{=0,386,486,586,686,1,5,9,10,99,100,12345,0xfffffffb,0xffffffff}, 0x00829777:u8{=0,1,2,2}, 0x00829778:u8{=0xff,0xff,0}, 0x00829779:u8{=0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}}")
