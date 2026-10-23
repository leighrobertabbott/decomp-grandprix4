#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item event handler, edx = event code, esi = the item record (+0xd width selector, +0xe the cell it
// edits, +0x1e flag byte).
//   1: nothing. 2, 3, and 4 when bit 2 of the item flag byte +0x1e is set: clears the byte flag at
//      0x007ab003 (0x0053daa6) and stores the dword [0x00abc080] into the cell (ebx = [esi+0xe]) through
//      0x00539a13, whose flags remain.
//   5, 6: clears the flag 0x0082fd88; when the byte 0x00abc0ac is set the page refresh 0x0052bae5 runs
//      (a pushal routine) and the byte is cleared.
// Always returns with edx = 0; eax/ebx are those of the store path.
// FUNCTION: GP4 0x0052c5c0
void __cdecl FUN_0052c5c0(gp4::Regs* r) {
    const uint32_t event = r->edx;
    const uint32_t item = r->esi;
    uint32_t arith;
    bool store = false;

    if (event == 1u) {
        arith = gp4::flags::sub32(event, 1u);
    } else if (event == 2u) {
        arith = gp4::flags::sub32(event, 2u);
        store = true;
    } else if (event == 3u) {
        arith = gp4::flags::sub32(event, 3u);
        store = true;
    } else if (event == 4u) {
        arith = gp4::flags::sub32(event, 4u);
        const uint32_t masked = GP4_FIELD(uint8_t, item, 0x1e) & 4u;
        arith = gp4::flags::logic8(masked);
        store = masked != 0u;
    } else if (event == 5u) {
        arith = gp4::flags::sub32(event, 5u);
        GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        const uint32_t pending = GP4_GLOBAL(uint8_t, 0x00abc0ac);
        arith = gp4::flags::sub8(pending, 0u);
        if (pending != 0u) {
            gp4::Regs c = *r;
            c.st_in = 0;
            c.st_out = 0;
            c.st_xin_mask = 0;
            c.st_xout_mask = 0;
            gp4::call_regs(0x0052bae5, c);
            arith = c.eflags;
            GP4_GLOBAL(uint8_t, 0x00abc0ac) = 0u;
        }
    } else {
        arith = gp4::flags::sub32(event, 6u);
        if (event == 6u) {
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
            const uint32_t pending = GP4_GLOBAL(uint8_t, 0x00abc0ac);
            arith = gp4::flags::sub8(pending, 0u);
            if (pending != 0u) {
                gp4::Regs c = *r;
                c.st_in = 0;
                c.st_out = 0;
                c.st_xin_mask = 0;
                c.st_xout_mask = 0;
                gp4::call_regs(0x0052bae5, c);
                arith = c.eflags;
                GP4_GLOBAL(uint8_t, 0x00abc0ac) = 0u;
            }
        }
    }

    if (store) {
        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.st_xin_mask = 0;
        c.st_xout_mask = 0;
        gp4::cdecl_<0x0053daa6, void>();
        c.eax = GP4_GLOBAL(uint32_t, 0x00abc080);
        c.ebx = GP4_FIELD(uint32_t, item, 0xe);
        gp4::call_regs(0x00539a13, c);
        r->eax = c.eax;
        r->ebx = c.ebx;
        arith = c.eflags;
    }
    r->edx = 0u;
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x0052c5c0, FUN_0052c5c0, "regs(eax:u32, ebx:u32, edx:u32{1,2,3,4,5,6,0,7}, esi:ptr[0x40]:{0xd:u8{=0,1,2,3}, 0xe:ptr[8]:bytes, 0x1e:u8}) -> (eax, ebx, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=set_0081d60f+tab_0081dc63+flags_0052bca6+script_0054d798+strs_0052c6be; gfields={0x00abc0ac:u8{=0,1,2}}")
