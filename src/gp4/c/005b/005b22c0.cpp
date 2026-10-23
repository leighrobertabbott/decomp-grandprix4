#include <gp4/gp4.h>

struct Object_005b22c0;
typedef int32_t(__fastcall* Method_005b22c0)(Object_005b22c0* self, void* /*edx*/);

#pragma pack(push, 1)
struct Object_005b22c0 { const uint32_t* Vptr00; };
// The routine is entered with `this` pointing at a secondary base 0xc bytes into the real object.
struct Unknown_005b22c0 { uint8_t Unknown00[8]; void* Target08; uint8_t Unknown0c[0xf4]; };
#pragma pack(pop)

// Reads the pending state through the object at +8 (0x005ac770, slot 0) and the flag byte from the record 0x005ab610,
// then calls the virtual method at vtable +0x10 of the primary object (this - 0xc); a flag of 1 additionally calls
// vtable +8, a flag of 0 vtable +0xc. Returns 0.
// FUNCTION: GP4 0x005b22c0
int32_t __fastcall FUN_005b22c0(Unknown_005b22c0* self, void* /*edx*/) {
    uint32_t pending = 0;
    uint8_t flag;
    gp4::thiscall_<0x005ac770, int32_t>(self->Target08, 0u, &pending);
    gp4::thiscall_<0x005ab610, int32_t>(reinterpret_cast<void*>(pending), &flag);
    Object_005b22c0* primary = reinterpret_cast<Object_005b22c0*>(reinterpret_cast<uint8_t*>(self) - 0xc);
    reinterpret_cast<Method_005b22c0>(primary->Vptr00[0x10 / 4])(primary, nullptr);
    if (flag == 1) {
        reinterpret_cast<Method_005b22c0>(primary->Vptr00[8 / 4])(primary, nullptr);
    }
    if (flag == 0) {
        reinterpret_cast<Method_005b22c0>(primary->Vptr00[0xc / 4])(primary, nullptr);
    }
    return 0;
}
GP4_IMPL(0x005b22c0, FUN_005b22c0, "thiscall(ptr[0x100]+0xc:{*bytes, 0:ptr[0x40]:{8:u32{=0x005a8930}, 0xc:u32{=0x005a85e0}, 0x10:u32{=0x005a85f0}}, 0x14:ptr[0x20]:{0:u32{=0x005f9c4c}, 6:u16[0..8], 8:ptr[0x40]:{0:ptr[0x20]:{*bytes, 0x10:i32{=0}, 0x14:u8{=0,1,2}}}, 0xc:ptr[0x20]:bytes}}) -> i32")
