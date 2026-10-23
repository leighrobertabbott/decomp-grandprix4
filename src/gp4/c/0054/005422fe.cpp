#include <gp4/gp4.h>
#include <gp4/flags.h>

// Shows one of two dialog records through 0x0053c8c8: [0x00830bac] == 0 shows the record 0x00831453 and
// is done; otherwise the record 0x00831467 is shown and, when the answer is 0 (`or eax, eax`), the
// datalog list is rebuilt with 0x00541f89 and 0x005420a8. Registers and flags thread through the callees.
// FUNCTION: GP4 0x005422fe
void __cdecl FUN_005422fe(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint32_t mode = GP4_GLOBAL(uint32_t, 0x00830bac);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(mode, 0u));
    if (mode == 0u) {
        c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(uint8_t, 0x00831453)));
        gp4::call_regs(0x0053c8c8, c);
    } else {
        c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(uint8_t, 0x00831467)));
        gp4::call_regs(0x0053c8c8, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        if (c.eax == 0u) {
            gp4::call_regs(0x00541f89, c);
            gp4::call_regs(0x005420a8, c);
        }
    }
    *r = c;
}
GP4_IMPL(0x005422fe, FUN_005422fe, "regs(ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=dlog_00537f02; gfields={0x00835846*0x7ff/4:ptr[0x80]:u8{=0x41,0x61,0x20,0x30,0}}")
