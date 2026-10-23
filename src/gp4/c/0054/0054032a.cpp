#include <gp4/gp4.h>
#include <gp4/flags.h>

// Per-frame session check, run only while the session byte 0x007ab020 is nonzero: the session poll 0x005404b6 and the
// id comparison 0x00541a0a run first. Equal ids go to 0x0054039b; otherwise, when the tick distance
// [0x0081e5bc] - [0x008305b4] is above 0x12 (unsigned) the event 9 is sent with 0x005403ca (al = 9, ebx = [0x00ae6b64],
// edx = 0). The queue pump 0x0053fbdb always follows. A zero session byte returns with the flags of its compare.
// Registers and flags come back as the last callee leaves them.
// FUNCTION: GP4 0x0054032a
void __cdecl FUN_0054032a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t session = GP4_GLOBAL(uint8_t, 0x007ab020);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(session, 0u));
    if (session != 0u) {
        gp4::call_regs(0x005404b6, c);
        gp4::call_regs(0x00541a0a, c);
        if ((c.eflags & gp4::ZF) != 0u) {
            gp4::call_regs(0x0054039b, c);
        } else {
            const uint32_t now = GP4_GLOBAL(uint32_t, 0x0081e5bc);
            const uint32_t then = GP4_GLOBAL(uint32_t, 0x008305b4);
            c.eax = now - then;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(now, then));
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0x12u));
            if (c.eax > 0x12u) {
                c.eax = (c.eax & 0xffffff00u) | 9u;
                c.ebx = GP4_GLOBAL(uint32_t, 0x00ae6b64);
                c.edx = 0u;
                gp4::call_regs(0x005403ca, c);
            }
        }
        gp4::call_regs(0x0053fbdb, c);
    }
    *r = c;
}
GP4_IMPL(0x0054032a, FUN_0054032a, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a+pkt_00830010+blocks_0054045b+script_all_00835846; gfields={0x00833f1c:ptr[0x100]:bytes, 0x00b1bb40:u32{=0,1}, 0x00ae6b64:u32{=0,1}, 0x007ab014:u32, 0x0081e5bc:u32{=0,5,0x10,0x20,0x40}, 0x008305b4:u32{=0,5,0x10,0x20,0x40}, 0x00b1b8d8*22/0x1c:u32{=0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2}}; emu=skip:win32 PeekMessageA")
