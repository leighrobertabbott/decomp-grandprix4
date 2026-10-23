#include <gp4/gp4.h>
#include <gp4/flags.h>

// Reloads the datalog state when the circuit number [0x007ad894] differs from the cached one [0x00830bb0]
// (stores it and runs the reset 0x00541f89), clears bit 7 of every channel record (0x005438a0), sets bit 7
// of byte +9 of the channel record at [0x006975cc] and appends it with 0x00537f33. eax is the circuit
// number, esi the record pointer; the registers and flags the callees leave come back.
// FUNCTION: GP4 0x00532e9c
void __cdecl FUN_00532e9c(gp4::Regs* r) {
    const uint32_t circuit = GP4_GLOBAL(uint32_t, 0x007ad894);
    const uint32_t cached = GP4_GLOBAL(uint32_t, 0x00830bb0);
    r->eax = circuit;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(circuit, cached));
    if (circuit != cached) {
        GP4_GLOBAL(uint32_t, 0x00830bb0) = circuit;
        gp4::call_regs(0x00541f89, *r);
    }
    gp4::call_regs(0x005438a0, *r);

    r->esi = GP4_GLOBAL(uint32_t, 0x006975cc);
    uint8_t* record = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->esi));
    record[9] = static_cast<uint8_t>(record[9] | 0x80u);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(record[9]));
    gp4::call_regs(0x00537f33, *r);
}
GP4_IMPL(0x00532e9c, FUN_00532e9c, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=fh_0081ea28+sort_00542224+sortkeys_005421e5+recs_005438a0+cur_00543942+dl_005420a8+dlog_00537f02; gfields={0x007ad894:u32{=0,1,2}, 0x00830bb0:u32{=0,1,2}, 0x006975cc:ptr[0x100]:{*bytes,0:u32{=0,0,0,1,2,3,0xffffffff}}, 0x00829bac:u32{=0xffffffff,0xffffffff,0x00a06000,0x00a06100}, 0x00829ba8:u32{=0x00a06040,0x00a06050,0x00a06080,0x00a06200}, 0x0081ea2c:u8{=0,0xff}, 0x00829bc4:u32{=0,1,0xffffffff}, 0x00829bcc:u32[0..7], 0x00829bd0:u32[0..7], 0x00835846*8/4:ptr[0x40]:u8{=0,0x11,0x20,0x41,0xff}}")
