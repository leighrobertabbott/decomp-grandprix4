#include <gp4/gp4.h>
#include <gp4/x87.h>

// The original copies every value with `fld dword` / `fstp dword` (a signalling NaN comes out quiet).
static inline float CopyF32_004842a0(float v) { return gp4::x87::narrow_f32(gp4::x87::ext_f32(v)); }

#define PICK_004842a0(out, table, sel) \
    GP4_GLOBAL(float, out) = CopyF32_004842a0(GP4_ARRAY(const float, table)[GP4_GLOBAL(int32_t, sel)])

// Fills the 25 floats at 0x00a4d5f0 from five 5-entry float tables (0x00644310, 0x00644324,
// 0x00644338, 0x0064434c, 0x00644360; five consecutive outputs per table): output k is
// table[k / 5][selector k], where the 25 selectors are the dwords at 0x006442a8.
// FUNCTION: GP4 0x004842a0
void __cdecl FUN_004842a0() {
    PICK_004842a0(0x00a4d5f0, 0x00644310, 0x006442a8);
    PICK_004842a0(0x00a4d5f4, 0x00644310, 0x006442ac);
    PICK_004842a0(0x00a4d5f8, 0x00644310, 0x006442b0);
    PICK_004842a0(0x00a4d5fc, 0x00644310, 0x006442b4);
    PICK_004842a0(0x00a4d600, 0x00644310, 0x006442b8);
    PICK_004842a0(0x00a4d604, 0x00644324, 0x006442bc);
    PICK_004842a0(0x00a4d608, 0x00644324, 0x006442c0);
    PICK_004842a0(0x00a4d60c, 0x00644324, 0x006442c4);
    PICK_004842a0(0x00a4d610, 0x00644324, 0x006442c8);
    PICK_004842a0(0x00a4d614, 0x00644324, 0x006442cc);
    PICK_004842a0(0x00a4d618, 0x00644338, 0x006442d0);
    PICK_004842a0(0x00a4d61c, 0x00644338, 0x006442d4);
    PICK_004842a0(0x00a4d620, 0x00644338, 0x006442d8);
    PICK_004842a0(0x00a4d624, 0x00644338, 0x006442dc);
    PICK_004842a0(0x00a4d628, 0x00644338, 0x006442e0);
    PICK_004842a0(0x00a4d62c, 0x0064434c, 0x006442e4);
    PICK_004842a0(0x00a4d630, 0x0064434c, 0x006442e8);
    PICK_004842a0(0x00a4d634, 0x0064434c, 0x006442ec);
    PICK_004842a0(0x00a4d638, 0x0064434c, 0x006442f0);
    PICK_004842a0(0x00a4d63c, 0x0064434c, 0x006442f4);
    PICK_004842a0(0x00a4d640, 0x00644360, 0x006442f8);
    PICK_004842a0(0x00a4d644, 0x00644360, 0x006442fc);
    PICK_004842a0(0x00a4d648, 0x00644360, 0x00644300);
    PICK_004842a0(0x00a4d64c, 0x00644360, 0x00644304);
    PICK_004842a0(0x00a4d650, 0x00644360, 0x00644308);
}
GP4_IMPL(0x004842a0, FUN_004842a0, "cdecl() -> void; gfields={0x006442a8*25/4:i32[0..4], 0x00644310*25/4:u32}")
