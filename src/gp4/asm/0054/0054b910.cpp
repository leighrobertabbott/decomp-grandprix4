#include <gp4/gp4.h>
#include <gp4/flags.h>

// Copies the outgoing packet of slot (al & 7) into the send buffer. The 8 slots are 0x104 bytes apart from
// 0x007aa7b0: a length dword followed by that many bytes. The length goes to [0x007a97ac]; the first byte, with
// bit 3 of ah ORed in, and the remaining length - 1 bytes (`rep movsb`) go to the buffer at 0x007a97b0. When
// the byte [0x007aafd3] is set, the sender 0x00507410 (stdcall, two zero arguments) is run with ebx, ecx and edx
// saved around it; eax is restored too (the `pop eax` takes the copy pushed on entry). esi and edi end past the
// packet and past the copy, ecx at 0 (the count after the copy); the flags are those of the byte compare or
// the sender.
// FUNCTION: GP4 0x0054b910
void __cdecl FUN_0054b910(gp4::Regs* r) {
    const uint32_t value = r->eax;
    const uint8_t* record = GP4_ARRAY(const uint8_t, 0x007aa7b0) + (value & 7u) * 0x104u;
    const uint32_t length = *reinterpret_cast<const uint32_t*>(record);
    GP4_GLOBAL(uint32_t, 0x007a97ac) = length;

    uint8_t* out = GP4_ARRAY(uint8_t, 0x007a97b0);
    out[0] = static_cast<uint8_t>(record[4] | ((value >> 8) & 8u));
    const uint32_t rest = length - 1u;
    for (uint32_t i = 0u; i != rest; ++i) {
        out[1u + i] = record[5u + i];
    }

    r->esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(record + 4u + length));
    r->edi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(out + length));
    r->ecx = 0u;

    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    uint32_t f = gp4::flags::sub8(mode, 0u);
    if (mode != 0u) {
        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.st_xin_mask = 0;
        c.st_xout_mask = 0;
        c.eflags = gp4::flags::merge(c.eflags, f);
        const uint32_t args[2] = {0u, 0u};
        gp4::call_regs_stdcall(0x00507410, c, args);
        f = c.eflags;
    }
    r->eflags = gp4::flags::merge(r->eflags, f);
}
GP4_IMPL(0x0054b910, FUN_0054b910, "regs(eax:u32) -> (ecx, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007aa7b0*0x820/1:u8, 0x007aa7b0*8/0x104:u32[1..0x100], 0x007aafd3:u8{=0,1,2}, 0x00b1bb4c:u32{=0}}")
