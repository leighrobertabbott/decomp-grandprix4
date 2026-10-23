#include <gp4/gp4.h>
#include <gp4/flags.h>

// Stores eax - 0x884 (low byte) in the byte 0x0082fffe, then compares this machine's id [0x00b1bb40] with the host
// id [0x00ae6b64] (pushal/popal around everything, so only the flags escape). Equal ids look the slot for the id up
// with 0x00541d06: a found slot gets the byte at +0x15, a missing one runs 0x0054e232 (esi = 0x00540297). Different
// ids send command 8 (al = 8, ebx = host id, cl = the stored byte, edx = 0) to 0x005403ca. The flags are those of the
// last compare / `or eax, eax` / callee that ran.
// FUNCTION: GP4 0x00540269
void __cdecl FUN_00540269(gp4::Regs* r) {
    GP4_GLOBAL(uint8_t, 0x0082fffe) = static_cast<uint8_t>(r->eax - 0x884u);

    const uint32_t self = GP4_GLOBAL(uint32_t, 0x00b1bb40);
    const uint32_t host = GP4_GLOBAL(uint32_t, 0x00ae6b64);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = self;
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(self, host));

    if (self == host) {
        gp4::call_regs(0x00541d06, c);
        const uint32_t slot = c.eax;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(slot));
        if (slot != 0u) {
            GP4_FIELD(uint8_t, slot, 0x15) = GP4_GLOBAL(uint8_t, 0x0082fffe);
        } else {
            c.esi = 0x00540297u;
            gp4::call_regs(0x0054e232, c);
        }
    } else {
        c.eax = (self & 0xffffff00u) | 8u;
        c.ebx = host;
        c.ecx = (c.ecx & 0xffffff00u) | GP4_GLOBAL(uint8_t, 0x0082fffe);
        c.edx = 0u;
        gp4::call_regs(0x005403ca, c);
    }

    r->eflags = c.eflags;
}
GP4_IMPL(0x00540269, FUN_00540269, "regs(eax:u32, ecx:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a+kind_00541cdb+slotsel_00540884+host_00b1bb40; gfields={0x007ab014:u32, 0x0081e5bc:u32}")
