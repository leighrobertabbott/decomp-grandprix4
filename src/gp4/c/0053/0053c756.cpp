#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu mouse/hit-state step. Does nothing (carry set) while the byte 0x0082fd79 is not 0xff. Otherwise
// the latch byte 0x0082fd6b decides: with bit 4 set the pending flag dword 0x007a979c either clears the
// latch (mode 5) or, once the repeat countdown byte 0x007ab003 is 0, sets it to 2 and copies the saved
// position (0x82fd7c/0x82fd80) to the hit position (0x82fd94/0x82fd98) (mode 3); with the bit clear a
// pending flag sets the latch to 4, the countdown to 0x0a and loads the position from the +8/+0xa words of
// the menu item reached by following the chain 0x82fd34 [0x82fd45] times (mode 2). The mode goes to
// 0x82fd9c, bit 1 of 0x82fd6a is set and the hook 0x54ef3e runs; carry is then clear. eax, ebx, ecx,
// edx and esi are left as the paths load them; the flags are those of the last compare/or.
// FUNCTION: GP4 0x0053c756
void __cdecl FUN_0053c756(gp4::Regs* r) {
    const uint8_t gate = GP4_GLOBAL(uint8_t, 0x0082fd79);
    uint32_t flags = gp4::flags::sub8(gate, 0xffu);
    bool carry = true;

    if (gate == 0xffu) {
        uint32_t mode = 0u;
        const uint32_t pending = GP4_GLOBAL(uint32_t, 0x007a979c);
        r->eax = pending;
        flags = gp4::flags::logic32(pending);

        if ((GP4_GLOBAL(uint8_t, 0x0082fd6b) & 4u) != 0u) {
            if (pending == 0u) {
                GP4_GLOBAL(uint8_t, 0x0082fd6b) = 0u;
                mode = 5u;
            } else {
                const uint8_t countdown = GP4_GLOBAL(uint8_t, 0x007ab003);
                flags = gp4::flags::sub8(countdown, 0u);
                if (countdown == 0u) {
                    GP4_GLOBAL(uint8_t, 0x007ab003) = 2u;
                    mode = 3u;
                    r->ebx = GP4_GLOBAL(uint32_t, 0x0082fd7c);
                    r->eax = GP4_GLOBAL(uint32_t, 0x0082fd80);
                    GP4_GLOBAL(uint32_t, 0x0082fd94) = r->ebx;
                    GP4_GLOBAL(uint32_t, 0x0082fd98) = r->eax;
                }
            }
        } else if (pending != 0u) {
            GP4_GLOBAL(uint8_t, 0x0082fd6b) = 4u;
            GP4_GLOBAL(uint8_t, 0x007ab003) = 0x0au;
            r->ecx = GP4_GLOBAL(uint8_t, 0x0082fd45);
            gp4::call_regs(0x0053d98c, *r);
            const uint32_t item = r->esi;
            r->ebx = GP4_FIELD(uint16_t, item, 8);
            r->eax = GP4_FIELD(uint16_t, item, 0xa);
            GP4_GLOBAL(uint32_t, 0x0082fd7c) = r->ebx;
            GP4_GLOBAL(uint32_t, 0x0082fd80) = r->eax;
            GP4_GLOBAL(uint32_t, 0x0082fd94) = r->ebx;
            GP4_GLOBAL(uint32_t, 0x0082fd98) = r->eax;
            mode = 2u;
        }

        if (mode != 0u) {
            r->edx = mode;
            GP4_GLOBAL(uint32_t, 0x0082fd9c) = mode;
            const uint32_t state = GP4_GLOBAL(uint8_t, 0x0082fd6a) | 2u;
            GP4_GLOBAL(uint8_t, 0x0082fd6a) = static_cast<uint8_t>(state);
            flags = gp4::flags::logic8(state);
            r->eflags = gp4::flags::merge(r->eflags, flags);
            gp4::call_regs(0x0054ef3e, *r);
            flags = r->eflags;
            carry = false;
        }
    }

    flags = carry ? (flags | gp4::CF) : (flags & ~gp4::CF);
    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x0053c756, FUN_0053c756, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32) -> (eax, ebx, ecx, edx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=menu_0084300a+sel_0053d8c5; gfields={0x0082fd79:u8{0xff,0xff,0xff,1}, 0x0082fd6b:u8{0,4,4,0xfe,0xff}, 0x007a979c:u32{0,1,5}, 0x007ab003:u8{0,0,2,0x0a}}")
