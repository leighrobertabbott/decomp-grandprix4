#include <gp4/gp4.h>
#include <gp4/flags.h>

// Range guard of the renderer's record walker: with the record pointer in ebx, runs the hand-written
// routine 0x0050e502 (register-passed, eax = the offset) only when 0x00868500 <= ebx < 0x00868504 (unsigned);
// otherwise returns with the flags of the last compare.
// FUNCTION: GP4 0x0050f811
void __cdecl FUN_0050f811(gp4::Regs* r) {
    using namespace gp4::flags;
    const uint32_t ebx = r->ebx;
    const uint32_t low = GP4_GLOBAL(uint32_t, 0x00868500);
    r->eflags = merge(r->eflags, sub32(ebx, low));
    if (ebx < low) {
        return;
    }
    const uint32_t high = GP4_GLOBAL(uint32_t, 0x00868504);
    r->eflags = merge(r->eflags, sub32(ebx, high));
    if (ebx >= high) {
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0050e502, c);
    r->eax = c.eax;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->ebx = c.ebx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x0050f811, FUN_0050f811, "regs(eax:u32[0..0x1ff], ebx:u32{=0x8f0000,0x900000,0x908000,0x910000,0x920000}) -> (eax, ecx, edx, ebx, esi, edi, ebp, cf, pf, af, zf, sf, of); gfields={0x007ad869:u8{=0}, 0x00868500:u32{=0x900000}, 0x00868504:u32{=0x910000}, 0x00645950:u32{=0,1}, 0x0073d1d8:u32[0..0x1ff], 0x0073d20c:u32{=0x73e45c}, 0x0073d210:u32{=0x73f45c}, 0x0073d250:u32{=0xa80000}, 0x0090007a:u16[0..0x7f], 0x0090807a:u16[0..0x7f], 0x0073d41c*4096/1:u8, 0x0073e41c*4096/1:u8, 0x0073f41c*128/1:u8, 0x0094ac00*256/4:u32, 0x0094b000*4096/1:u8, 0x00a80000*4096/1:u8, 0x00a81000*4096/1:u8, 0x00a82000*4096/1:u8, 0x00a83000*4096/1:u8, 0x00a84000*4096/1:u8, 0x00a85000*4096/1:u8, 0x00a86000*4096/1:u8, 0x00a87000*4096/1:u8, 0x00a88000*4096/1:u8}")
