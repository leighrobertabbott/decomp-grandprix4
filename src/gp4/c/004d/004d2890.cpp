#include <gp4/gp4.h>
#include <gp4/flags.h>

#pragma pack(push, 1)
struct Unknown_004d2890 {
    uint8_t Unknown00[0x8c];
    void* Held8c;
};
#pragma pack(pop)

union FloatBits_004d2890 {
    float value;
    uint32_t bits;
};

// Looks up entry byte * 7 + 0xd of the object held at +0x8c (0x005ab750) and, when there is one, runs the
// event initialiser 0x005ab5e0 on it with the sign-extended word second argument converted to float
// (`fild`/`fstp`). The index is built in eax: the byte goes into ax and the upper half of the incoming eax
// is kept (`movzx ax, byte [esp+4]; lea edx,[eax*8]; sub edx, eax; add edx, 0xd`), so the caller's eax is
// a hidden input (sibling of 0x004d27d0). The register block is threaded through both callees
// (ecx/edx/flags come back from them; with no entry the flags are those of `test eax, eax`).
// FUNCTION: GP4 0x004d2890
void __cdecl FUN_004d2890(gp4::Regs* r, uint32_t arg0, uint32_t arg1) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    const Unknown_004d2890* self = reinterpret_cast<const Unknown_004d2890*>(r->ecx);
    const uint32_t eax = (r->eax & 0xffff0000u) | (arg0 & 0xffu);
    const uint32_t scaled = eax * 8u;
    const uint32_t product = scaled - eax;
    c.ecx = reinterpret_cast<uint32_t>(self->Held8c);
    c.eax = eax;
    c.edx = product + 0xdu;
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(product, 0xdu));
    const uint32_t first[1] = {c.edx};
    gp4::call_regs_stdcall(0x005ab750, c, first);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
    if (c.eax != 0) {
        FloatBits_004d2890 payload;
        payload.value = static_cast<float>(static_cast<int32_t>(static_cast<int16_t>(arg1)));
        c.ecx = c.eax;
        const uint32_t second[1] = {payload.bits};
        gp4::call_regs_stdcall(0x005ab5e0, c, second);
    }
    *r = c;
}
GP4_IMPL(0x004d2890, FUN_004d2890,
         "regs(eax:u32{=0,1,0xffff0000}, ecx:ptr[0x98]:{0x8c:ptr[0x20]:{0x14:ptr[0x20]:{0:u32{=0x005f9c4c}, 4:u16, 6:u16[0..40], 8:ptr[0x100]:{0*64/4:nptr[0x100]:bytes}, 0xc:ptr[0x20]:bytes}}}, arg0:u32[0..5], arg1:i32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); pop=8")
