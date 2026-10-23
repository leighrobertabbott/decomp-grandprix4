#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c0a10 {
    uint8_t Unknown00[9];
    uint8_t Flag09;
};
#pragma pack(pop)

// When the byte flag at +9 is set, tail-calls 0x005c1bb0 on the same object; otherwise returns.
// FUNCTION: GP4 0x005c0a10
void __fastcall FUN_005c0a10(Unknown_005c0a10* self, void* /*edx*/) {
    if (self->Flag09 != 0) {
        gp4::thiscall_<0x005c1bb0, void>(self);
    }
}
GP4_IMPL(0x005c0a10, FUN_005c0a10, "thiscall(ptr[0x100]:{9:u8{=0,1}, 0x1c:u32{=0}}) -> void")
