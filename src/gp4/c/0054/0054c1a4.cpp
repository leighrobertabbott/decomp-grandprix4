#include <gp4/gp4.h>
#include <gp4/flags.h>

// Expands the text scripts 0xb8c and 0xb8d with 0x0054d798, into the buffers at 0x007ab4f4 ("GP3 2000 2
// Player Session") and 0x007ab514 ("GP3 2000 Network Session"). esi and edi are saved and restored around
// the calls; everything else, and the flags, are what the second expansion leaves.
// FUNCTION: GP4 0x0054c1a4
void __cdecl FUN_0054c1a4(gp4::Regs* r) {
    const uint32_t savedEsi = r->esi;
    const uint32_t savedEdi = r->edi;

    r->esi = 0xb8cu;
    r->edi = 0x007ab4f4u;
    gp4::call_regs(0x0054d798, *r);

    r->esi = 0xb8du;
    r->edi = 0x007ab514u;
    gp4::call_regs(0x0054d798, *r);

    r->esi = savedEsi;
    r->edi = savedEdi;
}
GP4_IMPL(0x0054c1a4, FUN_0054c1a4, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798; gfields={0x00838676*2/4:ptr[0x40]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}}")
