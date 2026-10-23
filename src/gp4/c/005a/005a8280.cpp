#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Object_005a8280 { const uint32_t* Vptr00; };
#pragma pack(pop)

typedef int32_t(__fastcall* Method9c)(Object_005a8280* self, void* /*edx*/, int32_t first, int32_t second);

// Virtual forwarder: passes both stack arguments unchanged to the method at vtable +0x9c of the
// same object (the original rewrites the arguments in place and tail-jumps; `ret 8` here).
// FUNCTION: GP4 0x005a8280
int32_t __fastcall FUN_005a8280(Object_005a8280* self, void* /*edx*/, int32_t first, int32_t second) {
    return reinterpret_cast<Method9c>(self->Vptr00[0x9c / 4])(self, nullptr, first, second);
}
GP4_IMPL(0x005a8280, FUN_005a8280, "thiscall(ptr[0x100]:{0:ptr[0xa8]:{0x9c:u32{=0x005a82a0}}}, i32, i32) -> i32")
