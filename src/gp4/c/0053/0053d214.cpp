#include <gp4/gp4.h>
#include <gp4/flags.h>

// Walks the item chain headed by the pointer [0x82fd34] (each item's dword +0 is the next link; no null
// test) for [0x82fd52] iterations. For each item: al = byte +0xc, ebx = dword +0xe, CF set (stc), then a
// pushal block runs 0x004fddd0(item) (a stdcall routine; popal restores every register but not the flags,
// so the flags it leaves flow on), and finally the item's own handler (dword +0x16) is called with
// esi = item, ecx = the remaining count, eax/ebx as loaded and the other registers as they stand.
// The item pointer and the count are pushed around the handler, so they are restored afterwards;
// `dec ecx; jne` keeps CF from the handler and sets the other flags.
// FUNCTION: GP4 0x0053d214
void __cdecl FUN_0053d214(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    uint32_t count = GP4_GLOBAL(uint32_t, 0x0082fd52);
    uint32_t item = GP4_GLOBAL(uint32_t, 0x0082fd34);
    for (;;) {
        item = GP4_FIELD(uint32_t, item, 0);
        c.eax = (c.eax & 0xffffff00u) | GP4_FIELD(uint8_t, item, 0xc);
        c.ebx = GP4_FIELD(uint32_t, item, 0xe);
        c.esi = item;
        c.ecx = count;
        c.eflags |= gp4::CF;   // stc
        {
            gp4::Regs t = c;
            const uint32_t args[1] = {item};
            gp4::call_regs_stdcall(0x004fddd0, t, args);
            c.eflags = t.eflags;
        }
        gp4::call_regs(GP4_FIELD(uint32_t, item, 0x16), c);
        c.esi = item;
        const uint32_t before = count;
        count -= 1u;
        c.ecx = count;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(before, c.eflags));
        if (count == 0u) {
            break;
        }
    }
    *r = c;
}
GP4_IMPL(0x0053d214, FUN_0053d214, "regs(eax:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0082fd34:ptr[0x30]:{0:ptr[0x30]:{0x16:u32{=0x52bca4,0x54e232,0x52bebb}, 0:ptr[0x30]:{0x16:u32{=0x52bca4,0x54e232,0x52bebb}, 0:ptr[0x30]:{0x16:u32{=0x52bca4,0x54e232,0x52bebb}}}}}, 0x0082fd52:u32{=1,2,3}, 0x00aa2d38:u32{=0,0x667108}}")
