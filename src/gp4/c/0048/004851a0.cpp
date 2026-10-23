#include <gp4/gp4.h>

// Fills three out-parameters: *out_a = 0x33, *out_b = 2 and *out_c = entry 0x0e of the dword array read by
// FUN_0045ee70. The first argument is unused.
// FUNCTION: GP4 0x004851a0
void __cdecl FUN_004851a0(int /*unused*/, uint32_t* out_a, uint32_t* out_b, uint32_t* out_c) {
    *out_a = 0x33;
    *out_b = 2;
    *out_c = gp4::cdecl_<0x0045ee70, uint32_t>(0x0e);
}
GP4_IMPL(0x004851a0, FUN_004851a0, "cdecl(i32, ptr[8]:bytes, ptr[8]:bytes, ptr[8]:bytes) -> void; globals=fuzz:i32")
