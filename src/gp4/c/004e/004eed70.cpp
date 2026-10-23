#include <gp4/gp4.h>

// Runs the element constructor 0x0048ec00 (via the array-constructor helper 0x00446870) over three arrays of
// 0x1c elements of 0xc bytes in each of 21 consecutive 0x54c-byte blocks starting at 0x00a97c38 (the arrays
// sit at block offsets 0, 0x150 and 0x2a4).
// FUNCTION: GP4 0x004eed70
void __cdecl FUN_004eed70() {
    uint8_t* block = reinterpret_cast<uint8_t*>(0x00a97d88);
    for (int32_t remaining = 0x15; remaining != 0; remaining--) {
        gp4::stdcall_<0x00446870, void>(block - 0x150, 0xc, 0x1c, 0x0048ec00);
        gp4::stdcall_<0x00446870, void>(block, 0xc, 0x1c, 0x0048ec00);
        gp4::stdcall_<0x00446870, void>(block + 0x154, 0xc, 0x1c, 0x0048ec00);
        block += 0x54c;
    }
}
GP4_IMPL(0x004eed70, FUN_004eed70, "cdecl() -> void")
