#include <gp4/gp4.h>
#include <gp4/flags.h>

// Save-file header block reader (datalog channel record). When the mode byte [0x00829ba3] is 0 it
// returns at once with CF = 1. Otherwise 0x00538112 opens the save file (CF = 1 on failure), and eax
// (preserved by that routine) is a channel index that must be below the count [0x00830bac]. The
// 0x20-byte record at 0x00830bb4 + 0x20 * index is copied to the buffer [0x006975cc] (rep movsb), then
// its body - [record + 0] * 0x1b bytes from the pointer [record + 0x1c] - is read behind it by
// 0x00538162, provided the end of the body stays below [0x006975d0]. Success closes the file
// (0x00538264) and returns CF = 0; every failure closes it, resets the log mode through 0x0053826a and
// returns CF = 1. Registers and flags thread through the callees.
// FUNCTION: GP4 0x00537fb6
void __cdecl FUN_00537fb6(gp4::Regs* r) {
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x00829ba3);
    if (mode == 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(mode, 0u) | gp4::CF);
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x00538112, c);
    bool ok = (c.eflags & gp4::CF) == 0u;
    if (ok) {
        const uint32_t index = c.eax;
        const uint32_t count = GP4_GLOBAL(uint32_t, 0x00830bac);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(index, count));
        ok = index < count;
        if (ok) {
            const uint32_t rec = 0x00830bb4u + index * 0x20u;
            const uint8_t* src = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(rec));
            const uint32_t dest = GP4_GLOBAL(uint32_t, 0x006975cc);
            uint8_t* dst = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(dest));
            for (uint32_t i = 0; i < 0x20u; ++i) {
                dst[i] = src[i];
            }
            const uint32_t body = GP4_GLOBAL(uint32_t, rec + 0x1cu);
            const uint32_t length = GP4_GLOBAL(uint32_t, rec) * 0x1bu;
            const uint32_t end = length + (dest + 0x20u);
            c.eax = end;
            c.ebx = rec;
            c.ecx = length;
            c.esi = body;
            c.edi = dest + 0x20u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(end, GP4_GLOBAL(uint32_t, 0x006975d0)));
            ok = end < GP4_GLOBAL(uint32_t, 0x006975d0);
            if (ok) {
                gp4::call_regs(0x00538162, c);
                ok = (c.eflags & gp4::CF) == 0u;
            }
        }
    }
    if (ok) {
        gp4::call_regs(0x00538264, c);
        c.eflags &= ~gp4::CF;
    } else {
        gp4::call_regs(0x00538264, c);
        gp4::call_regs(0x0053826a, c);
        c.eflags |= gp4::CF;
    }
    *r = c;
}
GP4_IMPL(0x00537fb6, FUN_00537fb6, "regs(eax:u32[0..40]) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=fh_0081ea28; gfields={0x00830bac:u32[0..40], 0x00830bb4*40/0x20:u32[0..3], 0x00830bb8*40/0x20:u32, 0x00830bbc*40/0x20:u32, 0x00830bc0*40/0x20:u32, 0x00830bc4*40/0x20:u32, 0x00830bc8*40/0x20:u32, 0x00830bcc*40/0x20:u32, 0x00830bd0*40/0x20:ptr[0x100]:bytes, 0x006975cc:u32{=0x00a06000}, 0x006975d0:u32{=0x00a06060,0x00a06100,0x00a06400}, 0x0081ea2c:u8{=0,0xff}, 0x00829bc4:u32{=0,1,0xffffffff}, 0x00829bcc:u32[0..7], 0x00829bd0:u32[0..7], 0x00835846*8/4:ptr[0x40]:u8{=0,0x11,0x20,0x41,0xff}}")
