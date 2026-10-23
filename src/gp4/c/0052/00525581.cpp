#include <gp4/gp4.h>
#include <gp4/flags.h>

// Session-update wrapper under pushal/popal: runs the track-position setup 0x00526da3 and the car-record
// loop 0x00551b64 in turn (both through their original addresses), then clears the byte 0x006f3c03. Every
// register is kept; the flags are those 0x00551b64 leaves (the mov changes none and popal restores none).
// FUNCTION: GP4 0x00525581
void __cdecl FUN_00525581(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x00526da3, c);
    gp4::call_regs(0x00551b64, c);
    GP4_GLOBAL(uint8_t, 0x006f3c03) = 0u;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00525581, FUN_00525581, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=ptrs_006f2f6c; wall=1200")
