#include <gp4/gp4.h>
#include <gp4/flags.h>

// Copies the registers and flags the routine leaves into the caller's register file.
static inline void commit(gp4::Regs* r, const gp4::Regs& c) {
    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}

// Failure exit that has not touched the log file: just the carry flag (stc).
static inline void failQuiet(gp4::Regs* r, gp4::Regs& c) {
    c.eflags |= gp4::CF;
    commit(r, c);
}

// Failure exit after the file was opened: closes it (0x00538264), resets the log mode through
// 0x0053826a (which leaves every register as it likes) and sets the carry flag.
static inline void failClose(gp4::Regs* r, gp4::Regs& c) {
    gp4::call_regs(0x00538264, c);
    gp4::call_regs(0x0053826a, c);
    c.eflags |= gp4::CF;
    commit(r, c);
}

// Datalog channel append (counterpart of the reader 0x00537fb6). With the log mode byte [0x829ba3]
// clear it fails at once (CF = 1). Otherwise 0x00538112 opens the save file, the 0x20-byte channel
// record from the buffer [0x6975cc] is copied to slot [0x830bac] of the table at 0x830bb4 (a count of
// 0x28 or more fails), its body of record[0] * 0x1b bytes is placed at the write position [0x829bac]
// (the end must not pass the limit [0x829ba8]; the address is stored at record + 0x1c) and written
// by 0x005381e6. Success advances the write position and the channel count, rebuilds the sorted
// channel list with 0x005420a8, closes the file with 0x00538264 and returns CF = 0. A failed write
// closes the file and resets the log mode through 0x0053826a (CF = 1). Registers and flags thread
// through the callees.
// FUNCTION: GP4 0x00537f33
void __cdecl FUN_00537f33(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x00829ba3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0u));
    if (mode == 0u) {
        failQuiet(r, c);
        return;
    }

    gp4::call_regs(0x00538112, c);
    if ((c.eflags & gp4::CF) != 0u) {
        failClose(r, c);
        return;
    }

    c.esi = GP4_GLOBAL(uint32_t, 0x006975cc);
    c.eax = GP4_GLOBAL(uint32_t, 0x00830bac);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0x28u));
    if (c.eax >= 0x28u) {
        failQuiet(r, c);
        return;
    }

    // imul eax, eax, 0x20 cannot overflow here; its flags are overwritten by the add.
    c.eax = c.eax * 0x20u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, 0x00830bb4u));
    c.eax += 0x00830bb4u;
    c.edi = c.eax;
    c.ebx = c.eax;
    c.ecx = 0x20u;

    // rep movsb: the 0x20-byte channel record from [0x6975cc] into its slot.
    {
        const uint8_t* src = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(c.esi));
        uint8_t* dst = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi));
        for (uint32_t n = 0x20u; n != 0u; --n) {
            *dst++ = *src++;
        }
        c.esi += 0x20u;
        c.edi += 0x20u;
        c.ecx = 0u;
    }

    c.edi = GP4_GLOBAL(uint32_t, 0x00829bac);
    c.eax = GP4_FIELD(uint32_t, c.ebx, 0);
    // imul eax, eax, 0x1b: its flags are overwritten by the add below.
    c.eax = static_cast<uint32_t>(static_cast<int32_t>(c.eax) * 0x1b);
    c.ecx = c.eax;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, c.edi));
    const bool carry = static_cast<uint64_t>(c.eax) + c.edi > 0xffffffffull;
    c.eax += c.edi;
    if (carry) {
        failQuiet(r, c);
        return;
    }

    const uint32_t limit = GP4_GLOBAL(uint32_t, 0x00829ba8);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, limit));
    if (c.eax > limit) {
        failQuiet(r, c);
        return;
    }

    GP4_FIELD(uint32_t, c.ebx, 0x1c) = c.edi;
    gp4::call_regs(0x005381e6, c);
    if ((c.eflags & gp4::CF) != 0u) {
        failClose(r, c);
        return;
    }

    c.eax = c.edi;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, c.ecx));
    c.eax += c.ecx;
    GP4_GLOBAL(uint32_t, 0x00829bac) = c.eax;

    const uint32_t count = GP4_GLOBAL(uint32_t, 0x00830bac);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(count, c.eflags));
    GP4_GLOBAL(uint32_t, 0x00830bac) = count + 1u;

    gp4::call_regs(0x005420a8, c);
    gp4::call_regs(0x00538264, c);
    c.eflags &= ~gp4::CF;
    commit(r, c);
}
GP4_IMPL(0x00537f33, FUN_00537f33, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=fh_0081ea28+sort_00542224+sortkeys_005421e5+recs_005438a0+cur_00543942+dl_005420a8; gfields={0x006975cc:ptr[0x100]:{*bytes,0:u32{=0,0,0,1,2,3,0xffffffff}}, 0x00829bac:u32{=0xffffffff,0xffffffff,0x00a06000,0x00a06100}, 0x00829ba8:u32{=0xffffffff,0xffffffff,0x00a06030,0x00a06160,0x00a06200}, 0x0081ea2c:u8{=0,0xff}, 0x00829bc4:u32{=0,1,0xffffffff}, 0x00829bcc:u32[0..7], 0x00829bd0:u32[0..7], 0x00835846*8/4:ptr[0x40]:u8{=0,0x11,0x20,0x41,0xff}}")
