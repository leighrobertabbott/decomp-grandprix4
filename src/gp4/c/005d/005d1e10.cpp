#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d1e10_Node {
    uint8_t Unknown00[8];
    Unknown_005d1e10_Node* Next08;
};
struct Unknown_005d1e10 {
    uint8_t Unknown00[0xc];
    Unknown_005d1e10_Node* Head0c;
};
#pragma pack(pop)

// Walks the singly linked list at +0xc (next pointer at +8) and threads the output pointer through the
// link collector 0x005d0910 of every node: each call appends the node's links to the dword list at `out` and
// returns the advanced pointer. Returns the final pointer (the argument itself for an empty list). `ret 4`.
// FUNCTION: GP4 0x005d1e10
uint32_t* __fastcall FUN_005d1e10(Unknown_005d1e10* self, void* /*edx*/, uint32_t* out) {
    Unknown_005d1e10_Node* node = self->Head0c;
    while (node != nullptr) {
        out = gp4::thiscall_<0x005d0910, uint32_t*>(node, out);
        node = node->Next08;
    }
    return out;
}
GP4_IMPL(0x005d1e10, FUN_005d1e10, "thiscall(ptr[0x20]:{0xc:nptr[0x80]:{0x8:nptr[0x80]:{0x8:nptr[0x80]:{0x8:u32{=0}, 0x10:u32{0xe,0xf,0x10,0x13,0x14,0x1d,0x1e}, 0x18:u32{=0,0x1234}, 0x50:u32{=0,0x2345}, 0x64:u32{=0,0x3456}, 0x74:u32{=0,0x4567}}, 0x10:u32{0xe,0xf,0x10,0x13,0x14,0x1d,0x1e}, 0x18:u32{=0,0x1234}, 0x50:u32{=0,0x2345}, 0x64:u32{=0,0x3456}, 0x74:u32{=0,0x4567}}, 0x10:u32{0xe,0xf,0x10,0x13,0x14,0x1d,0x1e}, 0x18:u32{=0,0x1234}, 0x50:u32{=0,0x2345}, 0x64:u32{=0,0x3456}, 0x74:u32{=0,0x4567}}}, ptr[0x40]:bytes) -> u32")
