#include <gp4/gp4.h>
#include <gp4/flags.h>

// The tables below are indexed by the constant edx = 1; the compiler would fold the base into an
// absolute address and hide the table globals from the shape audit.
static __declspec(noinline) uint32_t tableEntry(const uint32_t* base, uint32_t index) {
    return base[index];
}
static __declspec(noinline) void setTableEntry(uint32_t* base, uint32_t index, uint32_t value) {
    base[index] = value;
}

// Feeds one replay chunk (esi) into the save-slot rows. Copies [0x0088f61c] / [0x0088f620] to
// [0x00679ba8] / [0x00679bb8] and loads edi = the slot area [0x007a8e18]; eax is left holding the second
// value. Then, on the byte [0x007c2e72]:
//   != 0xff  0x005205cf resets the row bounds; unless the busy byte [0x007c2ea5] is set (flags of that
//            `cmp`), 0x0051361e copies the items at esi into the rows and 0x005137cb consumes the event
//            buffer. Registers and flags are whatever those routines leave.
//   == 0xff  0x005204d0 and 0x005205cf reset the row ring, then ring 1 is moved onto its lower bound:
//            [0x00679b24 + 4] = L1 = [0x00679b9c + 4] and [0x00679b34 + 4] = L1 + 1, or L1 when that
//            exceeds the upper bound [0x00679bac + 4] (signed). The chunk of pitch [0x006975c4] bytes at
//            esi is copied (rep movsb, direction from the incoming flags) into row L1 of the slot area
//            (edi = area + L1 * pitch, the 64-bit product leaves its high half in edx), and 0x005138e9
//            reads the two dwords after it (esi advanced) and leaves the registers and flags.
// FUNCTION: GP4 0x00513853
void __cdecl FUN_00513853(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    GP4_GLOBAL(uint32_t, 0x00679ba8) = GP4_GLOBAL(uint32_t, 0x0088f61c);
    c.eax = GP4_GLOBAL(uint32_t, 0x0088f620);
    GP4_GLOBAL(uint32_t, 0x00679bb8) = c.eax;
    c.edi = GP4_GLOBAL(uint32_t, 0x007a8e18);

    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007c2e72);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode != 0xffu) {
        gp4::call_regs(0x005205cf, c);
        const uint8_t busy = GP4_GLOBAL(uint8_t, 0x007c2ea5);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(busy, 0u));
        if (busy == 0u) {
            gp4::call_regs(0x0051361e, c);
            gp4::call_regs(0x005137cb, c);
        }
        *r = c;
        return;
    }

    gp4::call_regs(0x005204d0, c);
    gp4::call_regs(0x005205cf, c);

    c.edx = 1u;
    const uint32_t* lowBound = GP4_ARRAY(const uint32_t, 0x00679b9c);
    uint32_t row = tableEntry(lowBound, 1u);
    setTableEntry(GP4_ARRAY(uint32_t, 0x00679b24), 1u, row);
    row += 1u;
    if (static_cast<int32_t>(row) > static_cast<int32_t>(tableEntry(GP4_ARRAY(const uint32_t, 0x00679bac), 1u))) {
        row = tableEntry(lowBound, 1u);
    }
    setTableEntry(GP4_ARRAY(uint32_t, 0x00679b34), 1u, row);

    const uint32_t first = tableEntry(lowBound, 1u);
    const uint64_t product = static_cast<uint64_t>(first) * GP4_GLOBAL(uint32_t, 0x006975c4);
    const uint32_t before = c.edi;
    c.eax = static_cast<uint32_t>(product);
    c.edx = static_cast<uint32_t>(product >> 32);
    c.edi = before + c.eax;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(before, c.eax));

    c.ecx = GP4_GLOBAL(uint32_t, 0x006975c4);
    const uint32_t step = ((c.eflags & 0x400u) != 0u) ? 0xffffffffu : 1u;
    while (c.ecx != 0u) {
        GP4_FIELD(uint8_t, c.edi, 0) = GP4_FIELD(uint8_t, c.esi, 0);
        c.esi += step;
        c.edi += step;
        c.ecx -= 1u;
    }
    gp4::call_regs(0x005138e9, c);
    *r = c;
}
GP4_IMPL(0x00513853, FUN_00513853, "regs(ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:ptr[0x1a010]:u32{1,2,3,0}) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=ring_00512d68+rows_0051361e+rows_005137cb; gfields={0x0088f61c:i32[4..5], 0x0088f620:i32[5..7], 0x007c2e72:u8{=0xff,0xff,0,1}, 0x007c2ea5:u8{=0,0,1}, 0x00679ba0:i32[0..3], 0x00679bb0:i32[0..4], 0x007a8e28:u32{=0xa06000,0xa06001,0xa06013,0xa06040}, 0x007a8e2c:u32{=0xa06040,0xa06040,0xa06041,0xa0607f}}")
