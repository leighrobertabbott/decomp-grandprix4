#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Node_005c0200 {
    int32_t Key00;
    uint8_t Unknown04[8];
    uint8_t Flag0c;
    uint8_t Unknown0d[0xb];
    Node_005c0200* Next18;
};
struct Unknown_005c0200 {
    uint8_t Unknown00[0x174];
    Node_005c0200* Head174;
};
#pragma pack(pop)

// Walks the singly linked list at +0x174 (next link at +0x18) for the node whose key (+0) equals the argument;
// the answer is in al: 1 when that node's flag byte (+0xc) is non-zero, 0 when it is clear or no node matches.
// The upper 24 bits of eax keep the address of the node that was reached (0 when the list ran out), because
// only al is written.
// FUNCTION: GP4 0x005c0200
uint32_t __fastcall FUN_005c0200(Unknown_005c0200* self, void* /*edx*/, int32_t key) {
    Node_005c0200* node = self->Head174;
    while (node != nullptr) {
        if (node->Key00 == key) {
            const uint32_t upper = reinterpret_cast<uint32_t>(node) & 0xffffff00u;
            return upper | (node->Flag0c != 0 ? 1u : 0u);
        }
        node = node->Next18;
    }
    return 0;
}
GP4_IMPL(0x005c0200, FUN_005c0200, "thiscall(ptr[0x180]:{0x174:nptr[0x20]:{0:i32{=1,2,3}, 0xc:u8{=0,1}, 0x18:nptr[0x20]:{0:i32{=1,2,3}, 0xc:u8{=0,1}, 0x18:nptr[0x20]:{0:i32{=1,2,3}, 0xc:u8{=0,1}}}}}, i32{=1,2,3,4}) -> u32")
