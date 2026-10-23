#include <gp4/gp4.h>
#include <gp4/flags.h>

// Formats the four bytes at addr as a dotted decimal address ("a.b.c.d", each byte through the decimal
// formatter 0x0054642c with no padding) into the text buffer at 0x007aafea. The `.` after the last byte
// is overwritten with the terminating zero. pushal/popal restore every register.
// FUNCTION: GP4 0x00541da3
void __stdcall FUN_00541da3(const uint8_t* addr) {
    uint8_t* cursor = GP4_ARRAY(uint8_t, 0x007aafea);
    for (uint32_t i = 0; i < 4u; ++i) {
        gp4::Regs c = {};
        c.eax = addr[i];
        c.ebx = 0u;
        c.ecx = 3u;
        c.edi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(cursor));
        gp4::call_regs(0x0054642c, c);
        cursor = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi));
        *cursor = 0x2eu;
        ++cursor;
    }
    cursor[-1] = 0u;
}
GP4_IMPL(0x00541da3, FUN_00541da3, "stdcall(ptr[8]:bytes) -> void")
