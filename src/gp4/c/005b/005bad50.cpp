#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Node_005bad50 {
    Node_005bad50* Next00;
    uint8_t Unknown04[4];
    uint32_t Index08;
};
struct List_005bad50 {
    uint8_t Unknown00[0x10];
    Node_005bad50* Head10;
};
#pragma pack(pop)

// Walks the node list at +0x10 (next pointer at +0 of each node, a table index at +8) and returns 1
// when any node's index selects a nonzero byte of the table at 0x00b304d4, else 0.
// FUNCTION: GP4 0x005bad50
uint8_t __fastcall FUN_005bad50(List_005bad50* self, void* /*edx*/) {
    uint8_t result = 0;
    for (Node_005bad50* node = self->Head10; node != 0; node = node->Next00) {
        if (GP4_ARRAY(uint8_t, 0x00b304d4)[node->Index08] != 0) {
            result = 1;
        }
    }
    return result;
}
GP4_IMPL(0x005bad50, FUN_005bad50,
         "thiscall(ptr[0x20]:{0x10:nptr[0x20]:{0:nptr[0x20]:{0:nptr[0x20]:{0:u32{=0}, 8:u32[0..255]}, 8:u32[0..255]}, 8:u32[0..255]}}) -> u8; gfields={0x00b304d4*256/1:u8{=0,1}}")
