#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Node_005c2360;
typedef uint32_t* (__fastcall* CollectLinks_005c2360)(Node_005c2360* self, void* /*edx*/, uint32_t* out);
struct Node_005c2360 {
    const uint8_t* Vtable00;
    uint8_t Unknown04[8];
    Node_005c2360* Next0c;
};
struct Unknown_005c2360 {
    uint8_t Unknown00[0xc];
    void* Members0c;
    uint8_t Unknown10[8];
    Node_005c2360* Children18;
};
#pragma pack(pop)

// Threads the output pointer through the virtual link collector (vtable +0x5c) of every child in the list at +0x18
// (next pointer at +0xc of each child), then through 0x005d1e10 on the object at +0xc when it is set; returns the
// final pointer. `ret 4`.
// FUNCTION: GP4 0x005c2360
uint32_t* __fastcall FUN_005c2360(Unknown_005c2360* self, void* /*edx*/, uint32_t* out) {
    for (Node_005c2360* node = self->Children18; node != nullptr; node = node->Next0c) {
        const CollectLinks_005c2360 collect = *reinterpret_cast<const CollectLinks_005c2360*>(node->Vtable00 + 0x5c);
        out = collect(node, nullptr, out);
    }
    if (self->Members0c != nullptr) {
        out = gp4::thiscall_<0x005d1e10, uint32_t*>(self->Members0c, out);
    }
    return out;
}
GP4_IMPL(0x005c2360, FUN_005c2360, "thiscall(ptr[0x40]:{0xc:nptr[0x20]:{0xc:nptr[0x80]:{0x8:u32{=0}, 0x10:u32{0xe,0xf,0x10,0x13,0x14,0x1d,0x1e}, 0x18:u32{=0,0x1234}, 0x50:u32{=0,0x2345}, 0x64:u32{=0,0x3456}, 0x74:u32{=0,0x4567}}}, 0x18:nptr[0x80]:{0:ptr[0x80]:{0x5c:u32{=0x005d0910}}, 0xc:nptr[0x80]:{0:ptr[0x80]:{0x5c:u32{=0x005d0910}}, 0xc:u32{=0}, 0x10:u32{0xe,0xf,0x10,0x13,0x14,0x1d,0x1e}, 0x18:u32{=0,0x1234}, 0x50:u32{=0,0x2345}, 0x64:u32{=0,0x3456}, 0x74:u32{=0,0x4567}}, 0x10:u32{0xe,0xf,0x10,0x13,0x14,0x1d,0x1e}, 0x18:u32{=0,0x1234}, 0x50:u32{=0,0x2345}, 0x64:u32{=0,0x3456}, 0x74:u32{=0,0x4567}}}, ptr[0x200]:bytes) -> u32")
