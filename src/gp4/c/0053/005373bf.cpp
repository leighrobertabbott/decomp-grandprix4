#include <gp4/gp4.h>
#include <gp4/flags.h>

// Writes the NUL-terminated string at esi to the log file gp3log.txt. Nothing happens unless the log
// is enabled (the byte [0x00829778] is 0xff). In mode 2 ([0x00829777]) the file is opened on demand
// (0x00537361); once the open flag [0x00829779] is 0xff the string length is taken with 0x0054d8d0
// (eax) and WriteFile (thunk 0x005a491e) is called with the handle [0x00829794], the string, the
// length and &[0x00829798]; ebx, ecx and edx are saved around that call. In mode 2 the file is closed
// again afterwards (0x0053733f). Registers and flags thread through the callees; the flags of the
// early exits are those of the last compare.
// FUNCTION: GP4 0x005373bf
void __cdecl Log_Write(gp4::Regs* r) {
    const uint8_t enabled = GP4_GLOBAL(uint8_t, 0x00829778);
    if (enabled != 0xffu) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(enabled, 0xffu));
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x00829777);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 2u));
    if (mode == 2u) {
        gp4::call_regs(0x00537361, c);
    }
    const uint8_t opened = GP4_GLOBAL(uint8_t, 0x00829779);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(opened, 0xffu));
    if (opened != 0xffu) {
        *r = c;
        return;
    }
    gp4::call_regs(0x0054d8d0, c);
    const uint32_t ebx0 = c.ebx;
    const uint32_t ecx0 = c.ecx;
    const uint32_t edx0 = c.edx;
    const uint32_t args[5] = {GP4_GLOBAL(uint32_t, 0x00829794), c.esi, c.eax, 0x00829798u, 0u};
    gp4::call_regs_stdcall(0x005a491e, c, args);
    c.ebx = ebx0;
    c.ecx = ecx0;
    c.edx = edx0;
    const uint8_t mode2 = GP4_GLOBAL(uint8_t, 0x00829777);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode2, 2u));
    if (mode2 == 2u) {
        gp4::call_regs(0x0053733f, c);
    }
    *r = c;
}
GP4_IMPL(0x005373bf, Log_Write, "regs(eax:u32, esi:ptr[0x40]:u8{=0,0x41,0x20,0x30}) -> (eax, cf, pf, af, zf, sf, of); gfields={0x00829778:u8{=0xff,0xff,0xff,0}, 0x00829777:u8{=0,1,2,2}, 0x00829779:u8{=0xff,0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}}")
