#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Node_005bfbf0 {
    int32_t Key00;
    int32_t Value04;
    uint8_t Unknown08[0x10];
    const Node_005bfbf0* Next18;
};
struct Unknown_005bfbf0 {
    uint8_t Unknown00[0x14c];
    const int32_t* KeyPtr14c;
    uint8_t Unknown150[0x24];
    const Node_005bfbf0* List174;
    uint8_t Unknown178[0x88];
};
#pragma pack(pop)

// Walks the linked list at +0x174 (next pointer at +0x18 of each node) for the node whose first dword equals the
// dword the pointer at +0x14c points to; returns that node's dword at +4, or 0 when there is no pointer, no list or
// no match.
// FUNCTION: GP4 0x005bfbf0
int32_t __fastcall FUN_005bfbf0(const Unknown_005bfbf0* self, void* /*edx*/) {
    const int32_t* keyPtr = self->KeyPtr14c;
    if (keyPtr != nullptr) {
        const Node_005bfbf0* node = self->List174;
        if (node != nullptr) {
            const int32_t key = *keyPtr;
            do {
                if (node->Key00 == key) {
                    return node->Value04;
                }
                node = node->Next18;
            } while (node != nullptr);
        }
    }
    return 0;
}
GP4_IMPL(0x005bfbf0, FUN_005bfbf0, "thiscall(ptr[0x200]:{0x14c:nptr[8]:{0:i32{=0,1,2,3}}, 0x174:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32, 0x18:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32, 0x18:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32}}}}) -> i32")
