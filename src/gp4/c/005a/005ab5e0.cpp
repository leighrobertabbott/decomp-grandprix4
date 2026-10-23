#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab5e0 {
    uint8_t Unknown00[0x10];
    uint32_t Kind10;
    uint32_t Value14;
    uint8_t Unknown18[0xe8];
};
#pragma pack(pop)

// Event record initialiser, kind 1 with a dword payload: runs the common reset 0x005ab600 on the record,
// then stores kind 1 at +0x10 and the argument at +0x14. Returns 0.
// FUNCTION: GP4 0x005ab5e0
uint32_t __fastcall FUN_005ab5e0(Unknown_005ab5e0* self, void* /*edx*/, uint32_t value) {
    gp4::Regs c{};
    c.ecx = reinterpret_cast<uint32_t>(self);
    gp4::call_regs(0x005ab600, c);
    self->Kind10 = 1;
    self->Value14 = value;
    return 0;
}
GP4_IMPL(0x005ab5e0, FUN_005ab5e0, "thiscall(ptr[0x100]:bytes, i32) -> u32")
