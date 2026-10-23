#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab5c0 {
    uint8_t Unknown00[0x10];
    uint32_t Kind10;
    uint8_t Value14;
    uint8_t Unknown15[0xeb];
};
#pragma pack(pop)

// Event record initialiser, kind 0 with a byte payload: runs the common reset 0x005ab600 on the record,
// then stores kind 0 at +0x10 and the low byte of the argument at +0x14. Returns 0.
// FUNCTION: GP4 0x005ab5c0
uint32_t __fastcall FUN_005ab5c0(Unknown_005ab5c0* self, void* /*edx*/, uint32_t value) {
    gp4::Regs c{};
    c.ecx = reinterpret_cast<uint32_t>(self);
    gp4::call_regs(0x005ab600, c);
    self->Kind10 = 0;
    self->Value14 = static_cast<uint8_t>(value);
    return 0;
}
GP4_IMPL(0x005ab5c0, FUN_005ab5c0, "thiscall(ptr[0x100]:bytes, i32) -> u32")
