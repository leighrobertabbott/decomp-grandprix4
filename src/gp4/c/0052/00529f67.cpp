#include <gp4/gp4.h>
#include <gp4/flags.h>

// Kept out of line so the stores through the record pointer stay `[esi + off]` instead of folding into
// absolute addresses the original never names.
static __declspec(noinline) void InitFileRecord(uint32_t rec) {
    GP4_FIELD(uint8_t, rec, 0) = 0u;
    GP4_FIELD(uint32_t, rec, 0x34) = 0x624u;
    GP4_FIELD(uint32_t, rec, 0x44) = 0x38u;
    GP4_FIELD(uint32_t, rec, 0x48) = 0x38u;
    GP4_FIELD(uint32_t, rec, 0x4c) = 8u;
    GP4_FIELD(uint8_t, rec, 0x50) = 3u;
    GP4_FIELD(uint8_t, rec, 0x51) = 0xffu;
    GP4_FIELD(uint8_t, rec, 0x52) = 0xffu;
}

// File selector for the "SETUP.CSU" record (0x0081d23c): after 0x0052f5bd it fills the record (empty
// name, caption text 0x624, size window 0x38..0x38, type mask 8, mode bytes 3, 0xff, 0xff) and runs the
// file selector 0x0052e1bc on it. While that returns CF clear (a file was chosen) the file is handled by
// 0x00536679 and the selector runs again; on CF (cancel) 0x0052f5d7 ends the screen. One register block
// is threaded through the callees; the flags are those the last callee leaves.
// FUNCTION: GP4 0x00529f67
void __cdecl FUN_00529f67(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0052f5bd, c);
    for (;;) {
        c.esi = 0x0081d23cu;
        InitFileRecord(c.esi);
        gp4::call_regs(0x0052e1bc, c);
        if ((c.eflags & gp4::flags::CF) != 0u) {
            break;
        }
        gp4::call_regs(0x00536679, c);
    }
    gp4::call_regs(0x0052f5d7, c);
    *r = c;
}
GP4_IMPL(0x00529f67, FUN_00529f67, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=pool_005389b9+cell_00845192+rec_0052e42f+lower_00833e18+name_0082471a+surfcopy_00549d55; gfields={0x00a562e9:u8{=1,0xff}, 0x00835846*0x640/4:ptr[64]:layout=msgtxt_00536920}; emu=skip:win32 SetCurrentDirectoryA+PeekMessageA")
