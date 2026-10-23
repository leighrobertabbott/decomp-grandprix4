#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Node_005bfd80 {
    int32_t Key00;
    int32_t Value04;
    uint8_t Unknown08[0x10];
    const Node_005bfd80* Next18;
};
struct Unknown_005bfd80 {
    uint8_t Unknown00[0x174];
    const Node_005bfd80* List174;
    uint8_t Unknown178[0x454];
    const Unknown_005bfd80* Parent5cc;
};
#pragma pack(pop)

// Follows the parent chain at +0x5cc to the root object; when `mode` is 0 and `keyPtr` is set, looks up the
// root's list at +0x174 (next pointer at +0x18) for the node whose first dword equals *keyPtr and posts two
// records (kinds 6 and 0xd) for that node's dword at +4 through FUN_005b7bf0 on the object at 0xb2ea18.
// FUNCTION: GP4 0x005bfd80
void __fastcall FUN_005bfd80(const Unknown_005bfd80* self, void* /*edx*/, int32_t mode, const int32_t* keyPtr) {
    while (self->Parent5cc != nullptr) {
        self = self->Parent5cc;
    }
    if (mode == 0 && keyPtr != nullptr) {
        const Node_005bfd80* node = self->List174;
        if (node != nullptr) {
            const int32_t key = *keyPtr;
            while (node->Key00 != key) {
                node = node->Next18;
                if (node == nullptr) {
                    return;
                }
            }
            gp4::thiscall_<0x005b7bf0, void>((void*)0x00b2ea18, 6u, (uint32_t)node->Value04, 0u, 0u, 0u);
            gp4::thiscall_<0x005b7bf0, void>((void*)0x00b2ea18, 0xdu, (uint32_t)node->Value04, 0u, 0u, 0u);
        }
    }
}
GP4_IMPL(0x005bfd80, FUN_005bfd80,
         "thiscall(ptr[0x600]:{0x5cc:nptr[0x600]:{0x5cc:nptr[0x600]:{0x174:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32, 0x18:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32}}}, 0x174:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32, 0x18:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32}}}, 0x174:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32, 0x18:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32, 0x18:nptr[0x20]:{0:i32{=0,1,2,3}, 4:i32}}}}, i32{=0,1}, nptr[8]:{0:i32{=0,1,2,3}}) -> void; globals=fuzz:i32")
