#include <gp4/gp4.h>
#include <gp4/flags.h>

// Unlinks a node of the 16-byte record tree (records at [0x00829278], indexed from the signed base
// [0x00829710]; an index below the base is the static record 0x00829700; dword +0 is the parent link, +4 / +8
// the child links, -2 = none). The whole routine is pushal/popal wrapped: only the flags escape.
//   record +0 == -2          nothing to do
//   one child link == -2     0x00536db1 replaces the node by the other child (edx)
//   two children             0x00536f64 walks to the last node of the +4 chain, this routine unlinks that node
//                            (recursive call through its address), then 0x00536e63 puts it (edx) in place of the
//                            original node (eax).
static __declspec(noinline) uint32_t record_address(uint32_t index) {
    if (static_cast<int32_t>(index) < static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x00829710))) {
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(uint8_t, 0x00829700)));
    }
    return (((index - GP4_GLOBAL(uint32_t, 0x00829710)) & 0x1fffu) << 4) + GP4_GLOBAL(uint32_t, 0x00829278);
}

static inline uint32_t& field(uint32_t record, uint32_t off) {
    return *reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(record + off));
}

// FUNCTION: GP4 0x00536fb3
void __cdecl FUN_00536fb3(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint32_t node = r->eax;
    const uint32_t record = record_address(node);

    c.esi = record;
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(field(record, 0), 0xfffffffeu));
    if (field(record, 0) == 0xfffffffeu) {
        r->eflags = c.eflags;
        return;
    }

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(field(record, 8), 0xfffffffeu));
    if (field(record, 8) == 0xfffffffeu) {
        c.edx = field(record, 4);
        gp4::call_regs(0x00536db1, c);
        r->eflags = c.eflags;
        return;
    }

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(field(record, 4), 0xfffffffeu));
    if (field(record, 4) == 0xfffffffeu) {
        c.edx = field(record, 8);
        gp4::call_regs(0x00536db1, c);
        r->eflags = c.eflags;
        return;
    }

    gp4::call_regs(0x00536f64, c);
    gp4::call_regs(0x00536fb3, c);
    c.edx = c.eax;
    c.eax = node;
    gp4::call_regs(0x00536e63, c);
    r->eflags = c.eflags;
}
GP4_IMPL(0x00536fb3, FUN_00536fb3, "regs(eax:u32{0,1,5,0x100,0x101,0x105,0x1000,0x1001,0x1005,0x2fff,0xffffffff}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00829710:u32{=0,0,0x100,0x1000}, 0x00829700:u32{0xfffffffe,0,0,5}, 0x00829704:u32{0xfffffffe,0xfffffffe,0,1,5,0x1fff,0x80000000,0xffffffff}, 0x00829708:u32{=0xfffffffe}, 0x00829278:ptr[131072]:{0*4096/16:u32{0xfffffffe,0,0,1,5,0x100,0x105,0x1000,0xffffffff}, 4*4096/16:u32{0xfffffffe,0xfffffffe,0,1,5,0x100,0x105,0x1000,0xffffffff}, 8*4096/16:u32{0xfffffffe,0xfffffffe,0xfffffffe,0xffffffff,0x80000000,0xfffffff0}, 0x10000*4096/16:u32{0xfffffffe,0,0,1,5,0x100,0x105,0x1000,0xffffffff}, 0x10004*4096/16:u32{0xfffffffe,0xfffffffe,0,1,5,0x100,0x105,0x1000,0xffffffff}, 0x10008*4096/16:u32{0xfffffffe,0xfffffffe,0xfffffffe,0xffffffff,0x80000000,0xfffffff0}}}")
