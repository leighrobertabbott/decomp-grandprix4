#include <gp4/gp4.h>
#include <gp4/flags.h>

// One helper per call site so the compiler keeps the distinct calls.
static __declspec(noinline) void FlushPending() {
    gp4::cdecl_<0x004fe010, void>();
}
static __declspec(noinline) void UnderflowStub(gp4::Regs& c) {
    gp4::call_regs(0x0054e232, c);
}
static __declspec(noinline) void CallPoppedCase(gp4::Regs& c) {
    gp4::call_regs(0x0054fd4d, c);
}
static __declspec(noinline) void CallNewTopHandler(gp4::Regs& c) {
    gp4::call_regs(0x0054fc6f, c);
}
static __declspec(noinline) void CallRedraw(gp4::Regs& c) {
    gp4::call_regs(0x0054fbfb, c);
}

static inline uint32_t setLow8(uint32_t reg, uint32_t value) {
    return (reg & 0xffffff00u) | (value & 0xffu);
}

// dec byte: all arithmetic flags of value - 1 except CF, which is kept.
static inline uint32_t dec8(uint32_t value, uint32_t inFlags) {
    return (gp4::flags::sub8(value, 1u) & ~gp4::flags::CF) | (inFlags & gp4::flags::CF);
}

// Pops the top record of the menu-screen stack (depth byte [0x83e55c], 0x28-byte records at 0x83e55e,
// pushed by 0x54faff): runs the pending hook 0x4fe010, decrements the depth (an underflow, depth <= 0
// before the pop, runs the empty failure stub 0x54e232 with esi = 0x54fb9a inside pushal/popal), sends
// the popped record's kind byte to the case table 0x54fd4d (dl = 0), re-enters the new top record (if
// any) through the handler dispatcher 0x54fc6f (kind byte in al, operand dword +4 in esi, dl = 1), and
// finishes with the stack redraw 0x54fbfb. Registers and flags are those the redraw leaves.
// FUNCTION: GP4 0x0054fb87
void __cdecl FUN_0054fb87(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    FlushPending();

    const uint32_t before = GP4_GLOBAL(uint8_t, 0x0083e55c);
    const uint32_t depth = (before - 1u) & 0xffu;
    GP4_GLOBAL(uint8_t, 0x0083e55c) = static_cast<uint8_t>(depth);
    c.eflags = gp4::flags::merge(c.eflags, dec8(before, c.eflags));
    if (static_cast<int8_t>(before) < 1) {
        gp4::Regs stub = c;
        stub.esi = 0x0054fb9au;
        UnderflowStub(stub);
    }

    const uint32_t poppedOffset = GP4_GLOBAL(uint8_t, 0x0083e55c) * 0x28u;
    const uint32_t popped = poppedOffset + 0x0083e55eu;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(poppedOffset, 0x0083e55eu));
    c.edi = popped;
    c.eax = setLow8(popped, GP4_FIELD(uint8_t, c.edi, 0));
    c.edx = setLow8(c.edx, 0u);
    CallPoppedCase(c);

    const uint32_t count = GP4_GLOBAL(uint8_t, 0x0083e55c);
    const uint32_t below = count - 1u;
    c.eax = below;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(count, c.eflags));
    if (static_cast<int32_t>(below) >= 0) {
        const uint32_t topOffset = below * 0x28u;
        const uint32_t top = topOffset + 0x0083e55eu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(topOffset, 0x0083e55eu));
        c.edi = top;
        c.eax = setLow8(top, GP4_FIELD(uint8_t, c.edi, 0));
        c.edx = setLow8(c.edx, 1u);
        c.esi = GP4_FIELD(uint32_t, c.edi, 4);
        CallNewTopHandler(c);
    }
    CallRedraw(c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0054fb87, FUN_0054fb87, "regs(esi:ptr[0x10]:bytes) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+case_0054fd4d+list_00549db9+tbl_0054fbfb; wall=3600")
