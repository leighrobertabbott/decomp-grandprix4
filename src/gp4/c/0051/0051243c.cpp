#include <gp4/gp4.h>
#include <gp4/flags.h>

// Kept out of line so the call to the case body keeps its own address instead of merging with the table call.
static __declspec(noinline) void runCaseBody(gp4::Regs& c) {
    gp4::call_regs(0x0051248c, c);
}

// Case body of the state machine 0x00512311: runs the dispatcher command 0x56 with the mask word
// [0x007a9100] = 0xffffffdf. Any state other than 1 in [0x007ab020] continues in the state reset 0x00512311
// (a tail jump). With state 1 the selection flag [0x007ad8ae] is set to 0xff and command 0x6f picks the next
// case through the two-entry table at 0x00512484 (the answer, limited to 0..1, times four plus the table
// base; the target is a tail jump). One register block is threaded through every call and the flags are
// those of the last writer on the path.
// FUNCTION: GP4 0x0051243c
void __cdecl FUN_0051243c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint32_t, 0x007a9100) = 0xffffffdfu;
    c.eax = (c.eax & 0xffff0000u) | 0x56u;
    gp4::call_regs(0x00531f9c, c);

    const uint8_t state = GP4_GLOBAL(uint8_t, 0x007ab020);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(state, 1u));
    if (state != 1u) {
        gp4::call_regs(0x00512311, c);
        *r = c;
        return;
    }

    GP4_GLOBAL(uint8_t, 0x007ad8ae) = 0xffu;
    c.eax = (c.eax & 0xffff0000u) | 0x6fu;
    gp4::call_regs(0x00531f9c, c);

    uint32_t choice = c.eax;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(choice, 2u));
    if (choice >= 2u) {
        choice = 1u;
    }
    const uint32_t scaled = choice << 2;
    c.eax = scaled + 0x00512484u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(scaled, 0x00512484u));
    // The table dword is read at run time exactly like the original `jmp dword ptr cs:[eax]`; the case
    // body 0x0051248c (a registered start, one of the table targets) is called by its address.
    const uint32_t target = GP4_FIELD(uint32_t, c.eax, 0);
    if (target == 0x0051248cu) {
        runCaseBody(c);
    } else {
        gp4::call_regs(target, c);
    }
    *r = c;
}
GP4_IMPL(0x0051243c, FUN_0051243c, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=menu_0084300a+mitems_0053ddbb+save_0053ddbb; gfields={0x007ab020:u8{=0,1,2}}; emu=skip:win32 PeekMessageA")
