#include <gp4/gp4.h>
#include <gp4/flags.h>

// Opens the log file once: when the open flag byte [0x00829779] is not yet 0xff, the current
// directory is set through 0x005367b9 (eax = 1), "gp3log.txt" (0x0082977a) is created/opened with
// CreateFileA (GENERIC_READ|GENERIC_WRITE, no sharing, no security, OPEN_EXISTING (3),
// FILE_ATTRIBUTE_NORMAL) through the import thunk 0x005a48b8. On success the handle goes to
// [0x00829794], the flag [0x00829779] becomes 0xff and the file pointer is moved to the end
// (SetFilePointer, thunk 0x005a4936, FILE_END). ebx/ecx/edx are saved and restored around each Win32
// call; eax is the last API result (or untouched when the log is already open) and the flags are
// those of the last compare / API return.
// FUNCTION: GP4 0x00537361
void __cdecl FUN_00537361(gp4::Regs* r) {
    const uint8_t opened = GP4_GLOBAL(uint8_t, 0x00829779);
    if (opened == 0xffu) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(opened, 0xffu));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eax = 1u;
    gp4::call_regs(0x005367b9, c);

    const uint32_t ebx0 = c.ebx;
    const uint32_t ecx0 = c.ecx;
    const uint32_t edx0 = c.edx;

    const uint32_t openArgs[7] = {
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x0082977a))),
        0xc0000000u, 0u, 0u, 3u, 0x80u, 0u};
    gp4::call_regs_stdcall(0x005a48b8, c, openArgs);
    c.ebx = ebx0;
    c.ecx = ecx0;
    c.edx = edx0;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xffffffffu));
    if (c.eax != 0xffffffffu) {
        GP4_GLOBAL(uint32_t, 0x00829794) = c.eax;
        GP4_GLOBAL(uint8_t, 0x00829779) = 0xffu;

        const uint32_t seekArgs[4] = {GP4_GLOBAL(uint32_t, 0x00829794), 0u, 0u, 2u};
        gp4::call_regs_stdcall(0x005a4936, c, seekArgs);
        c.ebx = ebx0;
        c.ecx = ecx0;
        c.edx = edx0;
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
GP4_IMPL(0x00537361, FUN_00537361, "regs(eax:u32) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00829779:u8{0xff,0,1}, 0x008339ae:u8{0,1,2,0xff}}")
