#include <gp4/gp4.h>
#include <gp4/flags.h>

// Input-queue refresh: when the mode byte [0x007aafd3] is 0xff, the network message check 0x005074a0 runs
// (ebx, ecx and edx are saved around it). A non-zero answer, or an idle word [0x007a9476] == 0, then runs
// the poll 0x0054ac8b with al = 3 and the update 0x0054a2c3 and sets the word [0x007a9476] to 4. One
// register block is threaded through the callees; the flags are those of the last flag writer.
// FUNCTION: GP4 0x0054b8c5
void __cdecl FUN_0054b8c5(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode < 0xffu) {
        *r = c;
        return;
    }
    const uint32_t savedEbx = c.ebx;
    const uint32_t savedEcx = c.ecx;
    const uint32_t savedEdx = c.edx;
    gp4::call_regs(0x005074a0, c);
    c.ebx = savedEbx;
    c.ecx = savedEcx;
    c.edx = savedEdx;

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0u));
    if (c.eax == 0u) {
        const uint16_t idle = GP4_GLOBAL(uint16_t, 0x007a9476);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(idle, 0u));
        if (idle != 0u) {
            *r = c;
            return;
        }
    }
    c.eax = (c.eax & 0xffffff00u) | 3u;
    gp4::call_regs(0x0054ac8b, c);
    gp4::call_regs(0x0054a2c3, c);
    GP4_GLOBAL(uint16_t, 0x007a9476) = 4u;
    *r = c;
}
GP4_IMPL(0x0054b8c5, FUN_0054b8c5, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3; gfields={0x007aafd3:u8{=0,0xff,0xff,0xff}, 0x00b1bb4c:u32{=0}, 0x007a9476:u16{=0,0,1,4}, 0x00b1c8c8:u32{=1,2}}; emu=skip:win32 PeekMessageA")
