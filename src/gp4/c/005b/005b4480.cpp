#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b4480 { const uint32_t* Vptr00; };
#pragma pack(pop)

// Constructor: runs the base constructor 0x005a7ab0 with the argument, then stores the vtable pointer
// 0x005fa094. Returns this.
// FUNCTION: GP4 0x005b4480
Unknown_005b4480* __fastcall FUN_005b4480(Unknown_005b4480* self, void* /*edx*/, uint32_t capacity) {
    gp4::thiscall_<0x005a7ab0, void*>(self, capacity);
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005fa094);
    return self;
}
GP4_IMPL(0x005b4480, FUN_005b4480, "thiscall(ptr[0x20]:bytes, u32) -> u32")
