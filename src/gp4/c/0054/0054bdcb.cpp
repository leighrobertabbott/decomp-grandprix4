#include <gp4/gp4.h>
#include <gp4/flags.h>

// Start-up drive scan, run by WinMain right after the main window exists. It records the current directory in
// "C:\" (0x0081e6ea, GetCurrentDirectoryA through the thunk 0x005a48a0), makes the save directory (0x00537132),
// builds "<cwd>" and "<cwd>\GPSAVES" through the string expander 0x0054d7c0 (esi = source, edi = destination,
// appended to by the second call), stores the bit mask of the logical drives (GetLogicalDrives, 0x005a48e8) in
// [0x0081e5d4], then asks GetDriveTypeA (0x005a48e2) for the 26 root paths "A:\" .. "Z:\" (the letter is patched
// into the template at 0x00823100) into the byte table 0x0081ea08, and calls GetVolumeInformationA (0x005a495a)
// for every fixed drive (type 3). [0x0081e5d8] is set to 0xff and the routine returns -1 in eax. ecx, esi,
// edi and ebp come back as passed in; the Win32 calls keep ebx/ecx/edx around them where the original pushes
// them. The flags are those of the final `dec ecx` (ZF set), with the carry of the last drive-type compare or call.
// FUNCTION: GP4 0x0054bdcb
void __cdecl FUN_0054bdcb(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint32_t entryEcx = c.ecx;
    const uint32_t entryEsi = c.esi;
    const uint32_t entryEdi = c.edi;
    const uint32_t entryEbp = c.ebp;

    {
        const uint32_t sb = c.ebx, sc = c.ecx, sd = c.edx;
        const uint32_t args[2] = {0x104u, 0x0081e6eau};
        gp4::call_regs_stdcall(0x005a48a0, c, args);
        c.ebx = sb;
        c.ecx = sc;
        c.edx = sd;
    }
    gp4::call_regs(0x00537132, c);
    c.esi = 0x0081e6eau;
    c.edi = 0x0081e7f2u;
    gp4::call_regs(0x0054d7c0, c);
    c.esi = 0x0081e9ffu;
    gp4::call_regs(0x0054d7c0, c);
    {
        const uint32_t sb = c.ebx, sc = c.ecx, sd = c.edx;
        gp4::call_regs(0x005a48e8, c);
        c.ebx = sb;
        c.ecx = sc;
        c.edx = sd;
    }
    GP4_GLOBAL(uint32_t, 0x0081e5d4) = c.eax;
    c.esi = 0x00833822u;
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, c);

    c.ecx = 0x1au;
    c.edi = 0x0081ea08u;
    do {
        c.eax = 0x5bu - c.ecx;
        GP4_GLOBAL(uint8_t, 0x00823100) = static_cast<uint8_t>(c.eax);
        const uint32_t sc = c.ecx, sdi = c.edi;
        const uint32_t args[1] = {0x00823100u};
        gp4::call_regs_stdcall(0x005a48e2, c, args);
        c.ecx = sc;
        c.edi = sdi;
        *reinterpret_cast<uint8_t*>(c.edi) = static_cast<uint8_t>(c.eax);
        c.edi += 1u;
        c.ecx -= 1u;
    } while (c.ecx != 0u);

    c.ecx = 0x1au;
    c.esi = 0x0081ea08u;
    do {
        const uint8_t type = *reinterpret_cast<const uint8_t*>(c.esi);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(type, 3u));
        if (type == 3u) {
            c.eax = 0x5bu - c.ecx;
            GP4_GLOBAL(uint8_t, 0x00823100) = static_cast<uint8_t>(c.eax);
            const uint32_t sc = c.ecx, ssi = c.esi;
            const uint32_t args[8] = {0x00823100u, 0x00823200u, 0xffu, 0x00833826u,
                                      0x0083382au, 0x0083382eu, 0x00822300u, 0xffu};
            gp4::call_regs_stdcall(0x005a495a, c, args);
            c.ecx = sc;
            c.esi = ssi;
        }
        c.esi += 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.ecx, c.eflags));
        c.ecx -= 1u;
    } while (c.ecx != 0u);

    GP4_GLOBAL(uint8_t, 0x0081e5d8) = 0xffu;
    c.eax = 0xffffffffu;
    c.ecx = entryEcx;
    c.esi = entryEsi;
    c.edi = entryEdi;
    c.ebp = entryEbp;
    *r = c;
}
GP4_IMPL(0x0054bdcb, FUN_0054bdcb, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); emu=skip:win32 GetVolumeInformationA")
