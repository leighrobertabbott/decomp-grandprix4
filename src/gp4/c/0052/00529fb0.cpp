#include <gp4/gp4.h>
#include <gp4/flags.h>

// Setup-file chooser loop (the file record is the static block at 0x0081d23c, whose first bytes hold the
// name "SETUP.CSU"). After the screen setup 0x0052f5bd the record is reset on every pass: the name is
// emptied and +0x34 = 0x625, +0x44 = +0x48 = 0xf28, +0x4c = 0x10, the bytes +0x50 = 4, +0x51 = 0 and
// +0x52 = 0xff are set. The file dialog 0x0052e1bc runs on it (esi = the record, carry set = cancelled);
// a chosen file is handled by 0x00536679 and the dialog starts over, cancelling ends the loop and
// 0x0052f5d7 restores the screen. One register block is threaded through every call, so the flags and
// registers are those of the last callee.
// FUNCTION: GP4 0x00529fb0
void __cdecl FUN_00529fb0(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0052f5bd, c);
    for (;;) {
        c.esi = 0x0081d23cu;
        GP4_FIELD(uint8_t, c.esi, 0) = 0u;
        GP4_FIELD(uint32_t, c.esi, 0x34) = 0x625u;
        GP4_FIELD(uint32_t, c.esi, 0x44) = 0xf28u;
        GP4_FIELD(uint32_t, c.esi, 0x48) = 0xf28u;
        GP4_FIELD(uint32_t, c.esi, 0x4c) = 0x10u;
        GP4_FIELD(uint8_t, c.esi, 0x50) = 4u;
        GP4_FIELD(uint8_t, c.esi, 0x51) = 0u;
        GP4_FIELD(uint8_t, c.esi, 0x52) = 0xffu;
        gp4::call_regs(0x0052e1bc, c);
        if ((c.eflags & gp4::flags::CF) != 0u) {
            break;
        }
        gp4::call_regs(0x00536679, c);
    }
    gp4::call_regs(0x0052f5d7, c);
    *r = c;
}
GP4_IMPL(0x00529fb0, FUN_00529fb0, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=pool_005389b9+cell_00845192+rec_0052e42f+lower_00833e18+name_0082471a; gfields={0x0081e4f8:u8{=1}, 0x00a562e9:u8{=0}, 0x008293c4:i32{=-1,0}, 0x008293cc:u32[0..0x3ff], 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
