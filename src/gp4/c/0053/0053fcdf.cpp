#include <gp4/gp4.h>
#include <gp4/flags.h>

// Session timeout check, called by 0x0053fbdb when the two session ids differ. The slot of the id [0x00ae6b64]
// (0x00541d8d, -1 when there is none) selects the 8-byte time stamp at 0x0083002b + 8 * slot. When the performance
// counter (0x0054e733, edx:eax) is more than 0x4446390 ticks (20 s) past that stamp (64-bit compare: high half
// of the difference above zero, or zero with the low half above the limit), the screen 0x0053c8c8 is run on the
// record at 0x00830670: result 0 re-stamps the slot with the current counter, any other result runs the menu
// state change 0x00540035. A plain `ret` ends it, so eax, edx, edi, esi and the flags are whatever the last
// callee or compare left.
// FUNCTION: GP4 0x0053fcdf
void __cdecl FUN_0053fcdf(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = GP4_GLOBAL(uint32_t, 0x00ae6b64);
    gp4::call_regs(0x00541d8d, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xffffffffu));
    if (c.eax != 0xffffffffu) {
        const uint32_t scaled = c.eax << 3;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(scaled, 0x0083002bu));
        c.eax = scaled + 0x0083002bu;
        c.edi = c.eax;
        gp4::call_regs(0x0054e733, c);

        const uint32_t stampLow = GP4_FIELD(uint32_t, c.edi, 0);
        const uint32_t stampHigh = GP4_FIELD(uint32_t, c.edi, 4);
        const uint32_t borrow = c.eax < stampLow ? 1u : 0u;
        c.eax = c.eax - stampLow;
        c.edx = c.edx - stampHigh - borrow;

        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.edx, 0u));
        bool elapsed = static_cast<int32_t>(c.edx) > 0;
        if (!elapsed) {
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.edx));
            if (c.edx == 0u) {
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0x04446390u));
                elapsed = c.eax > 0x04446390u;
            }
        }

        if (elapsed) {
            c.esi = 0x00830670u;
            gp4::call_regs(0x0053c8c8, c);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 2u));
            const uint32_t slot = c.eax < 2u ? c.eax : 1u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(slot << 2, 0x0053fd30u));
            c.eax = (slot << 2) + 0x0053fd30u;
            if (slot == 0u) {
                c.eax = GP4_GLOBAL(uint32_t, 0x00ae6b64);
                gp4::call_regs(0x00541d8d, c);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xffffffffu));
                if (c.eax != 0xffffffffu) {
                    const uint32_t entry = c.eax << 3;
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(entry, 0x0083002bu));
                    c.eax = entry + 0x0083002bu;
                    c.edi = c.eax;
                    gp4::call_regs(0x0054e733, c);
                    GP4_FIELD(uint32_t, c.edi, 0) = c.eax;
                    GP4_FIELD(uint32_t, c.edi, 4) = c.edx;
                }
            } else {
                gp4::call_regs(0x00540035, c);
            }
        }
    }
    *r = c;
}
GP4_IMPL(0x0053fcdf, FUN_0053fcdf, "regs(ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+stamps_0053fd63; gfields={0x00ae6b64:u32{=1,2,3,0,5}, 0x00a562e9:u8{=0,1}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x0082fffd:u8{=0}, 0x00830674:u32{=0xffffffff,0,1}, 0x0083067c:u32[0..0x3ff], 0x00830680:u32[0..0x3ff]}; emu=skip:win32 PeekMessageA")
