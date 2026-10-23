#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ac700 { const uint32_t* Vptr00; };
#pragma pack(pop)

// FUNCTION: GP4 0x005ac700
Unknown_005ac700* __fastcall FUN_005ac700(Unknown_005ac700* self, void* /*edx*/, uint32_t capacity) {
    gp4::thiscall_<0x005a7ab0, void*>(self, capacity);
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005f9c4c);
    return self;
}
GP4_IMPL(0x005ac700, FUN_005ac700, "thiscall(ptr[0x20]:bytes, u32) -> u32")
