#include <gp4/gp4.h>

// Per-axis (x, y, z) tables of 14 points: the current row and the saved previous row (copied 0x38
// bytes below it by 0x00554c0a).
static const uint32_t kCurrent[3] = { 0x00871ce8u, 0x00872ae8u, 0x008738e8u };
static const uint32_t kPrevious[3] = { 0x00871cb0u, 0x00872ab0u, 0x008738b0u };

static inline int32_t tableAt(uint32_t table, uint32_t index) {
    return GP4_ARRAY(int32_t, table)[index];
}

// Builds the two vectors of the segment with index ebx (point pair from the byte table at 0x00875928)
// and normalises them with 0x0050ac27: 0x009630f0.. = half the sum of the pair's (b - a) differences
// of both rows, 0x009630e4.. = half the sum of the two points' (current - previous) steps. Then the
// cross product 0x0050a7e0, whose result 0x0050a952 packs into the three bytes stored at 0x00871ca8.
// pushal/popal restore every register; the flags are those left by 0x0050a952.
// FUNCTION: GP4 0x00554c52
void __cdecl FUN_00554c52(gp4::Regs* r) {
    const uint32_t index = r->ebx;
    const uint32_t pointA = GP4_ARRAY(uint8_t, 0x00875928)[index * 2];
    const uint32_t pointB = GP4_ARRAY(uint8_t, 0x00875928)[index * 2 + 1];

    int32_t* const edge = GP4_ARRAY(int32_t, 0x009630f0);     // 0x9630f0, f4, f8
    int32_t* const motion = GP4_ARRAY(int32_t, 0x009630e4);   // 0x9630e4, e8, ec
    for (int axis = 0; axis < 3; ++axis) {
        edge[axis] = ((tableAt(kCurrent[axis], pointB) - tableAt(kCurrent[axis], pointA))
                      + (tableAt(kPrevious[axis], pointB) - tableAt(kPrevious[axis], pointA))) >> 1;
    }
    for (int axis = 0; axis < 3; ++axis) {
        motion[axis] = ((tableAt(kCurrent[axis], pointA) - tableAt(kPrevious[axis], pointA))
                        + (tableAt(kCurrent[axis], pointB) - tableAt(kPrevious[axis], pointB))) >> 1;
    }

    gp4::Regs c = *r;
    c.esi = pointA;
    c.edi = pointB;

    c.eax = static_cast<uint32_t>(motion[0]);
    c.ebx = static_cast<uint32_t>(motion[1]);
    c.ecx = static_cast<uint32_t>(motion[2]);
    c.ebp = GP4_GLOBAL(uint32_t, 0x00963100);
    gp4::call_regs(0x0050ac27, c);
    motion[0] = static_cast<int32_t>(c.eax);
    motion[1] = static_cast<int32_t>(c.ebx);
    motion[2] = static_cast<int32_t>(c.ecx);
    GP4_GLOBAL(uint32_t, 0x00963100) = c.ebp;

    c.eax = static_cast<uint32_t>(edge[0]);
    c.ebx = static_cast<uint32_t>(edge[1]);
    c.ecx = static_cast<uint32_t>(edge[2]);
    c.ebp = GP4_GLOBAL(uint32_t, 0x009630fc);
    gp4::call_regs(0x0050ac27, c);
    edge[0] = static_cast<int32_t>(c.eax);
    edge[1] = static_cast<int32_t>(c.ebx);
    edge[2] = static_cast<int32_t>(c.ecx);
    GP4_GLOBAL(uint32_t, 0x009630fc) = c.ebp;

    gp4::call_regs(0x0050a7e0, c);
    gp4::call_regs(0x0050a952, c);
    GP4_GLOBAL(uint32_t, 0x00871ca8) = c.eax;

    r->eflags = c.eflags;
}
GP4_IMPL(0x00554c52, FUN_00554c52, "regs(ebx:u32[0..15]) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00963104:u32, 0x00875928*32/1:u8[0..13], 0x00871cb0*28/4:i32[-0x400000..0x400000], 0x00872ab0*28/4:i32[-0x400000..0x400000], 0x008738b0*28/4:i32[-0x400000..0x400000]}")
