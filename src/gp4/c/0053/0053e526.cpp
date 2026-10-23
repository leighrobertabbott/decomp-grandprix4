#include <gp4/gp4.h>
#include <gp4/flags.h>

// Item-chain flag walk with a 96-bit mask (pushal/popal wrapper): the renderer hook 0x004fd310 (stdcall, four
// arguments esi, eax, edx, ebx) runs first. Then the chain is followed from the node esi ([node] = next) until a null
// link or the list head 0x00838c94; for each node the mask ebx:edx:eax is shifted right one place and the bit that leaves
// eax decides the flag byte at +0x1f: a set bit sets bit 5 (and marks bit 6 when it was clear), a clear bit clears bit 5
// (and marks bit 6 when it was set). All registers are restored; the flags are those of the exit test (`or esi, esi` or
// `cmp esi, 0x838c94`).
// FUNCTION: GP4 0x0053e526
void __cdecl FUN_0053e526(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t args[4] = {r->esi, r->eax, r->edx, r->ebx};
    gp4::call_regs_stdcall(0x004fd310, c, args);

    uint32_t esi = r->esi;
    uint32_t eax = r->eax;
    uint32_t edx = r->edx;
    uint32_t ebx = r->ebx;
    uint32_t arith;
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
        const uint32_t carryEbx = ebx & 1u;
        ebx >>= 1;
        const uint32_t carryEdx = edx & 1u;
        edx = (edx >> 1) | (carryEbx << 31);
        const uint32_t bit = eax & 1u;
        eax = (eax >> 1) | (carryEdx << 31);

        uint8_t flag = GP4_FIELD(uint8_t, esi, 0x1f);
        if (bit == 0u) {
            if ((flag & 0x20u) != 0u) {
                flag = static_cast<uint8_t>(flag & 0xdfu);
                flag = static_cast<uint8_t>(flag | 0x40u);
                GP4_FIELD(uint8_t, esi, 0x1f) = flag;
            }
        } else {
            if ((flag & 0x20u) == 0u) {
                flag = static_cast<uint8_t>(flag | 0x20u);
                flag = static_cast<uint8_t>(flag | 0x40u);
                GP4_FIELD(uint8_t, esi, 0x1f) = flag;
            }
        }
    }
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x0053e526, FUN_0053e526, "regs(eax:u32, ebx:u32, edx:u32, esi:ptr[0x28]:layout=snode1_0053e56a) -> (cf, pf, af, zf, sf, of)")
