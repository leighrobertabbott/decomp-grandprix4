#include <gp4/gp4.h>

struct Object_005b22a0;
typedef int32_t(__fastcall* Method10)(Object_005b22a0* self, void* /*edx*/, int32_t id, int32_t second, int32_t first);

#pragma pack(push, 1)
struct Object_005b22a0 { const uint32_t* Vptr00; };
struct Unknown_005b22a0 { uint8_t Unknown00[0x1c]; Object_005b22a0* Target1c; uint8_t Unknown20[0xe0]; };
#pragma pack(pop)

// Calls the virtual method at vtable +0x10 of the object at +0x1c with (0xffff, second, first)
// (the two stack arguments swapped; `ret 8`).
// FUNCTION: GP4 0x005b22a0
int32_t __fastcall FUN_005b22a0(Unknown_005b22a0* self, void* /*edx*/, int32_t first, int32_t second) {
    Object_005b22a0* target = self->Target1c;
    return reinterpret_cast<Method10>(target->Vptr00[0x10 / 4])(target, nullptr, 0xffff, second, first);
}
GP4_IMPL(0x005b22a0, FUN_005b22a0, "thiscall(ptr[0x100]:{0x1c:ptr[0x40]:{0:ptr[0x40]:{0x10:u32{=0x005a8350}}}}, i32, i32) -> i32")
