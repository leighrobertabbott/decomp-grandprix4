#include <gp4/gp4.h>

struct Unknown_005b79a0_Object;

typedef void(__thiscall* Unknown_005b79a0_Method)(Unknown_005b79a0_Object* object, int32_t first, int32_t second);

#pragma pack(push, 1)
struct Unknown_005b79a0_Object { const uint32_t* Vptr00; };
#pragma pack(pop)

// The low word of `packed` selects an object in the pointer table at 0x00b3d52c; when there is one, calls
// its virtual method at vtable +0x78 with (arg, the high word of `packed` sign-extended).
// FUNCTION: GP4 0x005b79a0
void __stdcall FUN_005b79a0(uint32_t packed, int32_t arg) {
    Unknown_005b79a0_Object* object = GP4_ARRAY(Unknown_005b79a0_Object*, 0x00b3d52c)[packed & 0xffff];
    if (object != nullptr) {
        Unknown_005b79a0_Method method = reinterpret_cast<Unknown_005b79a0_Method>(const_cast<uint32_t*>(object->Vptr00)[0x78 / 4]);
        method(object, arg, static_cast<int32_t>(packed) >> 16);
    }
}
GP4_IMPL(0x005b79a0, FUN_005b79a0, "stdcall(i32{=0,1,2,3,4,5,6,7,0x10001,0x20003,-0x7fffe,0x7fff0005}, i32) -> void; gfields={0x00b3d52c*8/4:nptr[0x100]:{0:ptr[0x100]:{0x78:u32{=0x005ab250}}}}")
