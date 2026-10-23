#include <gp4/gp4.h>
#include <gp4/flags.h>

// Opens the log file gp3log.txt when logging is on (the byte [0x00829777] is not zero). The current
// directory is set first (0x005367b9, al = the caller's selector); the file is then created with
// CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL)
// through the thunk 0x005a48b8 (ebx, ecx and edx are saved around it). On success the handle goes to
// [0x00829794], the enable and open flags [0x00829778] / [0x00829779] become 0xff and the line "Log
// opened:" is written by 0x005373bf; in mode 2 ([0x00829777]) the file is closed again at once
// (0x0053733f), and so it is when CreateFileA fails (-1). Registers and flags thread through the
// callees.
// FUNCTION: GP4 0x005372de
void __cdecl Log_Open(gp4::Regs* r) {
    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x00829777);
    if (mode == 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(mode, 0u));
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x005367b9, c);

    const uint32_t ebx0 = c.ebx;
    const uint32_t ecx0 = c.ecx;
    const uint32_t edx0 = c.edx;
    const uint32_t args[7] = {
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x0082977a))),
        0xc0000000u, 0u, 0u, 2u, 0x80u, 0u};
    gp4::call_regs_stdcall(0x005a48b8, c, args);
    c.ebx = ebx0;
    c.ecx = ecx0;
    c.edx = edx0;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xffffffffu));
    if (c.eax != 0xffffffffu) {
        GP4_GLOBAL(uint32_t, 0x00829794) = c.eax;
        GP4_GLOBAL(uint8_t, 0x00829778) = 0xffu;
        GP4_GLOBAL(uint8_t, 0x00829779) = 0xffu;
        c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x00829785)));
        gp4::call_regs(0x005373bf, c);
        const uint8_t mode2 = GP4_GLOBAL(uint8_t, 0x00829777);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode2, 2u));
        if (mode2 != 2u) {
            *r = c;
            return;
        }
    }
    gp4::call_regs(0x0053733f, c);
    *r = c;
}
GP4_IMPL(0x005372de, Log_Open, "regs(eax:u32) -> (eax, esi, cf, pf, af, zf, sf, of); gfields={0x00829777:u8{=0,1,2,2}, 0x00829778:u8{=0xff,0xff,0}, 0x00829779:u8{=0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}}")
