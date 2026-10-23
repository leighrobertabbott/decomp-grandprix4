#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Node_005bac20 {
    Node_005bac20* Next00;
    uint8_t Unknown04[4];
    int32_t Value08;
    uint8_t Unknown0c[4];
    int32_t Key10;
};
struct List_005bac20 {
    uint8_t Unknown00[0x10];
    Node_005bac20* Head10;
};
#pragma pack(pop)

// Looks up `key` in the singly linked list headed at +0x10 (next pointer at +0, key at +0x10 of each
// node) and returns the value stored at +8 of the first matching node, or 0 when there is none.
// FUNCTION: GP4 0x005bac20
int32_t __fastcall FUN_005bac20(List_005bac20* self, void* /*edx*/, int32_t key) {
    Node_005bac20* node = self->Head10;
    while (node != 0) {
        if (node->Key10 == key) {
            break;
        }
        node = node->Next00;
    }
    if (node == 0) {
        return 0;
    }
    return node->Value08;
}
GP4_IMPL(0x005bac20, FUN_005bac20,
         "thiscall(ptr[0x20]:{0x10:nptr[0x20]:{0:nptr[0x20]:{0:nptr[0x20]:{0:u32{=0}, 8:i32, 0x10:u32{=0,1,2,3}}, 8:i32, 0x10:u32{=0,1,2,3}}, 8:i32, 0x10:u32{=0,1,2,3}}}, i32{=0,1,2,3}) -> i32")
