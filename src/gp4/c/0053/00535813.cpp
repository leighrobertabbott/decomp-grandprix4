#include <gp4/gp4.h>
#include <gp4/flags.h>

static __declspec(noinline) void runLong(gp4::Regs& c) {
    gp4::call_regs(0x005358c8, c);
}

static __declspec(noinline) void runShort(gp4::Regs& c) {
    gp4::call_regs(0x0053584b, c);
}

// Screen-state reset around the front-end renderer calls. 0x00503530(0) runs inside a pushal/popal pair, the byte
// [0x007aafd8] is cleared, and then, depending on the mode byte [0x007aafd3] (0xff selects the longer routine
// 0x005358c8, anything else 0x0053584b), the routine runs; its registers and flags are the ones this function
// leaves. The renderer cleanup 0x00503ba0 followed by 0x004ffc10(0) is then run inside pushf/pushal ... popal/popf,
// so it has no effect on the registers or the flags.
// FUNCTION: GP4 0x00535813
void __cdecl FUN_00535813(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    {
        gp4::Regs s = c;
        const uint32_t args[1] = {0u};
        gp4::call_regs_stdcall(0x00503530, s, args);
        c.eflags = s.eflags;
    }
    GP4_GLOBAL(uint8_t, 0x007aafd8) = 0u;

    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        runLong(c);
    } else {
        runShort(c);
    }

    {
        gp4::Regs s = c;
        gp4::call_regs(0x00503ba0, s);
        const uint32_t args[1] = {0u};
        gp4::call_regs_stdcall(0x004ffc10, s, args);
    }
    *r = c;
}
GP4_IMPL(0x00535813, FUN_00535813, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007aafd3:u8{=0,0xff}, 0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
