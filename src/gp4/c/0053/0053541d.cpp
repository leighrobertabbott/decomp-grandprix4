#include <gp4/gp4.h>
#include <gp4/flags.h>

static __declspec(noinline) void runFirstSession(gp4::Regs& c) {
    gp4::call_regs(0x00535461, c);
}

static __declspec(noinline) void runNextSession(gp4::Regs& c) {
    gp4::call_regs(0x00535538, c);
}

// Starts a session: 0x00506d10 (posts a window message and returns the result in eax; ebx, ecx and edx are
// bracketed around it) must return nonzero, else CF is set and nothing else happens. Then the mode byte [0x007aafd3]
// becomes 0xff and the byte [0x007ab1a0] + 1 is stored in [0x007aafdb] and [0x007c2ea7] (and left in al); a session byte of
// 0xff runs 0x00535461, any other 0x00535538. The carry they return is the result (the exit flags are theirs; the
// jb/clc/stc only restates CF).
// FUNCTION: GP4 0x0053541d
void __cdecl FUN_0053541d(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x00506d10, c);
    c.ebx = r->ebx;
    c.ecx = r->ecx;
    c.edx = r->edx;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0u));
    if (c.eax == 0u) {
        c.eflags = gp4::flags::merge(c.eflags, c.eflags | gp4::flags::CF);
        *r = c;
        return;
    }

    GP4_GLOBAL(uint8_t, 0x007aafd3) = 0xffu;
    const uint8_t session = GP4_GLOBAL(uint8_t, 0x007ab1a0);
    const uint8_t next = static_cast<uint8_t>(session + 1u);
    c.eax = (c.eax & 0xffffff00u) | next;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(next, c.eflags));
    GP4_GLOBAL(uint8_t, 0x007aafdb) = next;
    GP4_GLOBAL(uint8_t, 0x007c2ea7) = next;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007ab1a0), 0xffu));
    if (GP4_GLOBAL(uint8_t, 0x007ab1a0) == 0xffu) {
        runFirstSession(c);
    } else {
        runNextSession(c);
    }
    *r = c;
}
GP4_IMPL(0x0053541d, FUN_0053541d, "regs(ebx:u32, ecx:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
