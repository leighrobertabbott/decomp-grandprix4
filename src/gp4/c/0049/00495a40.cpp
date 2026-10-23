#include <gp4/gp4.h>

// Fills three out-parameters: *first = 0x15, *second = 1 and *third = element 11 of the dword array
// read by 0x0045ee70. The first argument is not used.
// FUNCTION: GP4 0x00495a40
void __cdecl FUN_00495a40(int32_t /*unused*/, uint32_t* first, uint32_t* second, uint32_t* third) {
    *first = 0x15;
    *second = 1;
    *third = gp4::cdecl_<0x0045ee70, uint32_t>(0xb);
}
GP4_IMPL(0x00495a40, FUN_00495a40, "cdecl(i32, ptr[8]:bytes, ptr[8]:bytes, ptr[8]:bytes) -> void; globals=fuzz:i32")
