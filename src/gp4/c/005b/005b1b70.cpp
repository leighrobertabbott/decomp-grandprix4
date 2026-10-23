#include <gp4/gp4.h>

struct Unknown_005b1b70_Object;

#pragma pack(push, 1)
struct Unknown_005b1b70_Object { const uint32_t* Vptr00; };
struct Unknown_005b1b70 { uint8_t Unknown00[8]; Unknown_005b1b70_Object* Object08; };
#pragma pack(pop)

// Asks the object at +8 (virtual method at vtable +8, thiscall with (index, &out1, &out2)) for the entry
// `index`; returns out1, which starts as `this` and is whatever the method stores through its second
// argument. out2 starts as `index` (the method works on the caller's argument slot). eax at the call is the
// vtable pointer, ecx the object, edx the index, as the original leaves them.
// FUNCTION: GP4 0x005b1b70
int32_t __fastcall FUN_005b1b70(Unknown_005b1b70* self, void* /*edx*/, int32_t index) {
    Unknown_005b1b70_Object* object = self->Object08;
    int32_t out1 = reinterpret_cast<int32_t>(self);
    int32_t out2 = index;
    const uint32_t vtable = reinterpret_cast<uint32_t>(object->Vptr00);
    const uint32_t method = object->Vptr00[2];
    gp4::Regs regs = {};
    regs.eax = vtable;
    regs.ecx = reinterpret_cast<uint32_t>(object);
    regs.edx = static_cast<uint32_t>(index);
    const uint32_t args[3] = {static_cast<uint32_t>(index), reinterpret_cast<uint32_t>(&out1),
                              reinterpret_cast<uint32_t>(&out2)};
    gp4::call_regs_stdcall(method, regs, args);
    return out1;
}
GP4_IMPL(0x005b1b70, FUN_005b1b70, "thiscall(ptr[0x20]:{8:ptr[0x18]:{0:u32{=0x005f9a10}, 4:u16[0..8], 6:u16[0..8], 8:ptr[0x40]:bytes, 0xc:ptr[0x20]:bytes}}, i32{=0,1,2,3,4,5,6,7,8,9,-1,0x10001,0x20003}) -> i32")
