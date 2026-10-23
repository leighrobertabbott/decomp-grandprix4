#include <gp4/gp4.h>

// Copies the 16 dwords at +0xcfc of the object (ecx) to the first stack argument and the 16 dwords at
// +0xcbc to the second (two `rep movsd`). eax leaves holding the object, ecx the exhausted count 0;
// esi/edi are restored.
// FUNCTION: GP4 0x0046ff00
void __cdecl FUN_0046ff00(gp4::Regs* r, uint32_t* dst0, uint32_t* dst1) {
    const uint32_t* self = reinterpret_cast<const uint32_t*>(r->ecx);
    const uint32_t* src0 = self + 0xcfc / 4;
    const uint32_t* src1 = self + 0xcbc / 4;
    for (int i = 0; i < 16; ++i) {
        dst0[i] = src0[i];
    }
    for (int i = 0; i < 16; ++i) {
        dst1[i] = src1[i];
    }
    r->eax = r->ecx;
    r->ecx = 0;
}
GP4_IMPL(0x0046ff00, FUN_0046ff00, "regs(ecx:ptr[0xd48]:bytes, arg0:ptr[0x40]:bytes, arg1:ptr[0x40]:bytes) -> (eax, ecx); pop=8")
