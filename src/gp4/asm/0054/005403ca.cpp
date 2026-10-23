#include <gp4/gp4.h>
#include <gp4/flags.h>

// Network packet sender (al = packet kind 0..11, ebx = target, edx = flag byte dl, ecx = payload byte for
// the kind handlers). The whole routine runs between pushal and popal, so only memory and the flags of
// the last flag writer remain. A kind of 0xc or more only runs the empty routine 0x0054e232 (the flags are
// those of `cmp al, 0xc`). Otherwise the packet header dword at 0x007a97b0 becomes
// ([0x007ab014] & 0xffffff) | (kind << 24) | 0x80000000, the kind handler from the call table at
// 0x008307a8 appends its payload at 0x007a97b4 (edi is its output cursor), the packet length
// edi - 0x007a97b0 is stored at [0x007a97ac], the packet class 0x79 is announced through 0x00531f9c,
// [0x008305b4] takes [0x0081e5bc] and the stdcall sender 0x00507410 gets (ebx, movsx dl) with the
// caller's original ebx and edx.
// FUNCTION: GP4 0x005403ca
void __cdecl FUN_005403ca(gp4::Regs* r) {
    const uint32_t kind = r->eax & 0xffu;
    const uint32_t decide = gp4::flags::sub8(kind, 0xcu);
    if (kind >= 0xcu) {
        gp4::cdecl_<0x0054e232, void>();
        r->eflags = gp4::flags::merge(r->eflags, decide);
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t savedEbx = r->ebx;
    const uint32_t savedEdx = r->edx;
    c.edi = 0x007a97b0u;
    c.ebx = (GP4_GLOBAL(uint32_t, 0x007ab014) & 0x00ffffffu) | (r->eax << 24) | 0x80000000u;
    GP4_GLOBAL(uint32_t, 0x007a97b0) = c.ebx;
    c.edi += 4u;
    const uint32_t shifted = (r->eax & 0x7fu) << 2;
    c.eax = shifted + 0x008307a8u;
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(shifted, 0x008307a8u));
    gp4::call_regs(GP4_GLOBAL(uint32_t, c.eax), c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.edi, 0x007a97b0u));
    c.eax = c.edi - 0x007a97b0u;
    GP4_GLOBAL(uint32_t, 0x007a97ac) = c.eax;
    c.eax = 0x79u;
    gp4::call_regs(0x00531f9c, c);

    c.edx = savedEdx;
    c.ebx = savedEbx;
    c.eax = GP4_GLOBAL(uint32_t, 0x0081e5bc);
    GP4_GLOBAL(uint32_t, 0x008305b4) = c.eax;
    c.edx = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(c.edx)));
    const uint32_t args[2] = {c.ebx, c.edx};
    gp4::Regs d = c;
    gp4::call_regs_stdcall(0x00507410, d, args);
    r->eflags = gp4::flags::merge(r->eflags, d.eflags);
}
GP4_IMPL(0x005403ca, FUN_005403ca, "regs(eax:u32{0,1,2,3,4,5,6,7,8,9,10,11,0x12345602,0xdeadbe05,0xc,0x80}, ebx:u32, ecx:u32, edx:u32) -> (cf, pf, af, zf, sf, of); globals=layout=pkt_00830010+blocks_0054045b; gfields={0x007ab014:u32, 0x0081e5bc:u32}")
