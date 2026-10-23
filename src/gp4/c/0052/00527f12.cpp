#include <gp4/gp4.h>
#include <gp4/flags.h>

// Retry handler of the script-file loader 0x00527cd9. A busy byte (dword 0x0081ea40) guards re-entry: when it is
// already set only the open handle is closed (0x0053646a) and the routine returns with CF set. Otherwise the byte is
// raised and, for script mode byte 0x008339ae <= 1 (signed), the sound CD is probed (0x005368f2) and, when that finds
// nothing, the drive table is searched (0x005370bd); in the other modes the message state byte 0x007aafe0 is forced to
// 0xff around a pair of 0x0054b0ea calls and 0x0053c8c8 (esi = 0x0081cd60) and then restored; eax is set to 1.
// The busy byte is lowered again, the handle closed and `cmp eax, 1 ; cmc` leaves CF = (eax >= 1) (unsigned).
// FUNCTION: GP4 0x00527f12
void __cdecl FUN_00527f12(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    if (GP4_GLOBAL(uint32_t, 0x0081ea40) != 0u) {
        gp4::call_regs(0x0053646a, c);
        c.eflags |= gp4::flags::CF;
        *r = c;
        return;
    }

    GP4_GLOBAL(uint32_t, 0x0081ea40) = 1u;
    if (static_cast<int8_t>(GP4_GLOBAL(uint8_t, 0x008339ae)) > 1) {
        const uint32_t saved = (c.edx & 0xffffff00u) | GP4_GLOBAL(uint8_t, 0x007aafe0);
        c.edx = saved;
        GP4_GLOBAL(uint8_t, 0x007aafe0) = 0xffu;
        gp4::call_regs(0x0054b0ea, c);
        c.esi = 0x0081cd60u;
        gp4::call_regs(0x0053c8c8, c);
        c.edx = saved;
        GP4_GLOBAL(uint8_t, 0x007aafe0) = static_cast<uint8_t>(saved);
        gp4::call_regs(0x0054b0ea, c);
        c.eax = 1u;
    } else {
        gp4::call_regs(0x005368f2, c);
        if (c.eax == 0u) {
            gp4::call_regs(0x005370bd, c);
        }
    }
    GP4_GLOBAL(uint32_t, 0x0081ea40) = GP4_GLOBAL(uint32_t, 0x0081ea40) - 1u;
    gp4::call_regs(0x0053646a, c);
    const uint32_t arith = gp4::flags::sub32(c.eax, 1u) ^ gp4::flags::CF;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    *r = c;
}
GP4_IMPL(0x00527f12, FUN_00527f12, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3+case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+tab_00835846; gfields={0x0081ea40:u32{=0,0,0,1}, 0x008339ae:u8{=0,1,2,3}, 0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x008293ec:u32{=0xffffffff,0,1}, 0x008293f4:u32[0..0x3ff], 0x008293f8:u32[0..0x3ff], 0x0081ea08*26/1:u8{=0,1,2,3,4,6,7,8,9,10,11,12,13,14,15,5}}; emu=skip:win32 PeekMessageA")
