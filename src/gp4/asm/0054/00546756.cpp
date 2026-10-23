#include <gp4/gp4.h>
#include <gp4/flags.h>

// Formats the number eax as decimal text in the buffer 0x00823100 (no sign, no padding, at most two digits
// are produced by the original's loops for values below 100; larger values give a tens "digit" that is the
// whole quotient + '0') and prints it through 0x0054d211 (esi = the buffer). Every digit is stored with a
// DWORD write (`mov [esi], reg`), so the bytes after the digit hold the upper bytes of the stored value
// until the next store or the final zero byte overwrites them. A value below 10 (signed) is stored as
// eax + '0' without division. pushal/popal restore every register; the flags are those 0x0054d211 leaves.
static inline void StoreDword(uint32_t address, uint32_t value) {
    *reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(address)) = value;
}

// FUNCTION: GP4 0x00546756
void __cdecl FUN_00546756(gp4::Regs* r) {
    const uint32_t buffer = 0x00823100u;
    const int32_t value = static_cast<int32_t>(r->eax);
    uint32_t cursor = buffer;
    uint32_t edi = r->edi;

    if (value < 10) {
        StoreDword(cursor, static_cast<uint32_t>(value) + 0x30u);
    } else {
        const uint32_t quotient = static_cast<uint32_t>(value) / 10u;
        const uint32_t remainder = static_cast<uint32_t>(value) % 10u;
        edi = quotient + 0x30u;
        StoreDword(cursor, edi);
        ++cursor;
        StoreDword(cursor, remainder + 0x30u);
    }
    ++cursor;
    GP4_GLOBAL(uint8_t, cursor) = 0u;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = 0u;
    c.edi = edi;
    c.esi = buffer;
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(0u));
    gp4::call_regs(0x0054d211, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00546756, FUN_00546756, "regs(eax:i32[-0x100..0x2000]) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32")
