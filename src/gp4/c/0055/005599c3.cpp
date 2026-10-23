#include <gp4/gp4.h>

extern "C" void __cdecl __debugbreak(void);

// Copies dword +0x44 of the 0x160-byte ring record `from` into the record `to`.
static __declspec(noinline) void CopyLink(uint32_t to, uint32_t from) {
    GP4_FIELD(uint32_t, to, 0x44) = GP4_FIELD(uint32_t, from, 0x44);
}

// FUNCTION: GP4 0x005599c3
// pushal/popal. Splits the main ring span [0x866f00] .. [0x866f04] (0x160-byte records 0x8943a0 ..
// [0x866ecc], wrapping) and the second span [0x891500] .. [0x866ef8] at the four records
// [0x866ed0], [0x868518], [0x86851c], [0x866ed4]: the matching main-ring points are the nearest
// records found by 0x5598c0 (0x866f4c[0..5] main, 0x866f64[0..5] second span). Each of the five
// segment lengths in records goes to 0x866f7c[i] / 0x866f90[i] (a main length that is not positive
// gets the wrap [0x866ec4] added; zero, >= [0x866ed8] or a non-positive second length is an int3),
// then 0x559931 links each segment pair with the longer one leading. The wrap records 0x894240 and
// [0x866ecc] copy the links of the last and first ring records, 0x559976 asserts the linked ranges
// and 0x55998b marks two second-span ranges. popal restores every GPR; the flags are 0x55998b's.
void __cdecl FUN_005599c3(gp4::Regs* r) {
    uint32_t* const mainPts = GP4_ARRAY(uint32_t, 0x00866f4c);
    uint32_t* const sidePts = GP4_ARRAY(uint32_t, 0x00866f64);
    uint32_t* const mainLen = GP4_ARRAY(uint32_t, 0x00866f7c);
    uint32_t* const sideLen = GP4_ARRAY(uint32_t, 0x00866f90);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    sidePts[0] = GP4_GLOBAL(uint32_t, 0x00891500);
    mainPts[0] = GP4_GLOBAL(uint32_t, 0x00866f00);
    sidePts[2] = GP4_GLOBAL(uint32_t, 0x00868518);
    c.edi = sidePts[2];
    c.esi = GP4_GLOBAL(uint32_t, 0x00866f00);
    c.edx = GP4_GLOBAL(uint32_t, 0x00866f04);
    gp4::call_regs(0x005598c0, c);
    mainPts[2] = c.eax;

    sidePts[3] = GP4_GLOBAL(uint32_t, 0x0086851c);
    c.edi = sidePts[3];
    c.esi = GP4_GLOBAL(uint32_t, 0x00866f00);
    c.edx = GP4_GLOBAL(uint32_t, 0x00866f04);
    gp4::call_regs(0x005598c0, c);
    mainPts[3] = c.eax;

    sidePts[5] = GP4_GLOBAL(uint32_t, 0x00866ef8);
    mainPts[5] = GP4_GLOBAL(uint32_t, 0x00866f04);
    sidePts[1] = GP4_GLOBAL(uint32_t, 0x00866ed0);
    c.edi = sidePts[1];
    c.esi = mainPts[0];
    c.edx = mainPts[2];
    gp4::call_regs(0x005598c0, c);
    mainPts[1] = c.eax;

    sidePts[4] = GP4_GLOBAL(uint32_t, 0x00866ed4);
    c.edi = sidePts[4];
    c.esi = mainPts[3];
    c.edx = mainPts[5];
    gp4::call_regs(0x005598c0, c);
    mainPts[4] = c.eax;

    for (uint32_t i = 0; i != 5u; ++i) {
        uint32_t span = mainPts[i + 1] - mainPts[i];
        if (!(mainPts[i + 1] > mainPts[i])) {
            span += GP4_GLOBAL(uint32_t, 0x00866ec4);
            if (span == 0u || span >= GP4_GLOBAL(uint32_t, 0x00866ed8)) {
                __debugbreak();
            }
        }
        mainLen[i] = span / 0x160u;
        const uint32_t side = sidePts[i + 1] - sidePts[i];
        if (!(sidePts[i + 1] > sidePts[i])) {
            __debugbreak();
        }
        sideLen[i] = side / 0x160u;
    }

    for (uint32_t i = 0; i != 5u; ++i) {
        uint32_t lead = mainPts[i];
        uint32_t other = sidePts[i];
        uint32_t count = mainLen[i];
        uint32_t step = sideLen[i];
        if (static_cast<int32_t>(count) < static_cast<int32_t>(step)) {
            const uint32_t t = lead;
            lead = other;
            other = t;
            const uint32_t u = count;
            count = step;
            step = u;
        }
        c.ecx = i;
        c.edi = lead;
        c.ebx = other;
        c.eax = count;
        c.edx = step;
        gp4::call_regs(0x00559931, c);
    }

    const uint32_t lapEnd = GP4_GLOBAL(uint32_t, 0x00866ecc);
    CopyLink(lapEnd, 0x008943a0u);
    CopyLink(0x00894240u, lapEnd - 0x160u);

    c.edi = GP4_GLOBAL(uint32_t, 0x00891500);
    c.ebp = GP4_GLOBAL(uint32_t, 0x00866ef8);
    gp4::call_regs(0x00559976, c);
    c.edi = GP4_GLOBAL(uint32_t, 0x00866f00);
    c.ebp = GP4_GLOBAL(uint32_t, 0x00866ecc) + 0x160u;
    gp4::call_regs(0x00559976, c);
    c.edi = 0x00894240u;
    c.ebp = GP4_GLOBAL(uint32_t, 0x00866f04);
    gp4::call_regs(0x00559976, c);
    c.edi = GP4_GLOBAL(uint32_t, 0x00891500);
    c.ebp = GP4_GLOBAL(uint32_t, 0x00866ed0);
    gp4::call_regs(0x0055998b, c);
    c.edi = GP4_GLOBAL(uint32_t, 0x00866ed4);
    c.ebp = GP4_GLOBAL(uint32_t, 0x00866ef8);
    gp4::call_regs(0x0055998b, c);

    r->eflags = c.eflags;
}
GP4_IMPL(0x005599c3, FUN_005599c3, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x00866ecc:u32{=0x8959a0}, 0x00866ec4:u32{=0x1600}, 0x00866ed8:u32{=0x580,0xb00,0x1600}, 0x00866f00:u32{=0x895160,0x8952c0}, 0x00866f04:u32{=0x894920,0x894a80}, 0x00891500:u32{=0x895b00,0x895c60}, 0x00866ed0:u32{=0x895dc0,0x895f20}, 0x00868518:u32{=0x896080,0x8961e0}, 0x0086851c:u32{=0x896340,0x8964a0}, 0x00866ed4:u32{=0x896600,0x896760}, 0x00866ef8:u32{=0x8968c0,0x896a20}, 0x00894284*30/0x160:u32{=0,0xffffffff,0x900000,0x12345678}, 0x00894288*30/0x160:u32, 0x008943a8*16/0x160:i16[-200..200], 0x008943a4:i16[-16200..-15800], 0x00894504:i16[-14200..-13800], 0x00894664:i16[-12200..-11800], 0x008947c4:i16[-10200..-9800], 0x00894924:i16[-8200..-7800], 0x00894a84:i16[-6200..-5800], 0x00894be4:i16[-4200..-3800], 0x00894d44:i16[-2200..-1800], 0x00894ea4:i16[-200..200], 0x00895004:i16[1800..2200], 0x00895164:i16[3800..4200], 0x008952c4:i16[5800..6200], 0x00895424:i16[7800..8200], 0x00895584:i16[9800..10200], 0x008956e4:i16[11800..12200], 0x00895844:i16[13800..14200], 0x00895dc8*8/0x160:i16[200..700], 0x00895dc4:i16[7800..8200], 0x00895f24:i16[9800..10200], 0x00896084:i16[11800..12200], 0x008961e4:i16[13800..14200], 0x00896344:i16[-16200..-15800], 0x008964a4:i16[-14200..-13800], 0x00896604:i16[-12200..-11800], 0x00896764:i16[-10200..-9800]}")
