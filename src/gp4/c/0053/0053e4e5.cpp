#include <gp4/gp4.h>
#include <gp4/flags.h>

// Item-chain flag walk (pushal/popal wrapper). 0x004fd260(esi, eax, edx) runs first (stdcall, three
// arguments). Then the chain is followed from the node esi ([node] = next) until a null link or the
// list head 0x00838c94; for each node the bit mask in edx:eax is shifted right one place and the bit that
// leaves eax decides the flag byte at +0x1f: a set bit sets bit 5 (and marks bit 6 when it was clear),
// a clear bit clears bit 5 (and marks bit 6 when it was set). All registers are restored; the flags are
// those of the last flag-writing instruction.
// FUNCTION: GP4 0x0053e4e5
void __cdecl FUN_0053e4e5(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t args[3] = {r->esi, r->eax, r->edx};
    gp4::call_regs_stdcall(0x004fd260, c, args);
    uint32_t arith = c.eflags;

    uint32_t esi = r->esi;
    uint32_t eax = r->eax;
    uint32_t edx = r->edx;
    for (;;) {
        esi = GP4_FIELD(uint32_t, esi, 0);
        arith = gp4::flags::logic32(esi);
        if (esi == 0u) {
            break;
        }
        arith = gp4::flags::sub32(esi, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&GP4_GLOBAL(uint8_t, 0x00838c94))));
        if (esi == static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&GP4_GLOBAL(uint8_t, 0x00838c94)))) {
            break;
        }
        const uint32_t carryIn = edx & 1u;
        edx >>= 1;
        const uint32_t bit = eax & 1u;
        eax = (eax >> 1) | (carryIn << 31);

        uint8_t flag = GP4_FIELD(uint8_t, esi, 0x1f);
        arith = gp4::flags::logic8(flag & 0x20u);
        if (bit == 0u) {
            if ((flag & 0x20u) != 0u) {
                flag = static_cast<uint8_t>(flag & 0xdfu);
                GP4_FIELD(uint8_t, esi, 0x1f) = flag;
                arith = gp4::flags::logic8(flag);
                flag = static_cast<uint8_t>(flag | 0x40u);
                GP4_FIELD(uint8_t, esi, 0x1f) = flag;
                arith = gp4::flags::logic8(flag);
            }
        } else {
            if ((flag & 0x20u) == 0u) {
                flag = static_cast<uint8_t>(flag | 0x20u);
                GP4_FIELD(uint8_t, esi, 0x1f) = flag;
                arith = gp4::flags::logic8(flag);
                flag = static_cast<uint8_t>(flag | 0x40u);
                GP4_FIELD(uint8_t, esi, 0x1f) = flag;
                arith = gp4::flags::logic8(flag);
            }
        }
    }
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x0053e4e5, FUN_0053e4e5, "regs(eax:u32, edx:u32, esi:ptr[0x28]:layout=snode1_0053e56a) -> (cf, pf, af, zf, sf, of)")
