#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Node_005bb190 {
    int32_t Id00;
    uint32_t Unknown04;
    Node_005bb190* Next08;
};
struct Unknown_005bb190 {
    Node_005bb190* Head00;
    int32_t Counts04[1];
};
#pragma pack(pop)

// Walks the singly linked list headed at +0: every node's reference count (the dword at +4 + 4*id of the
// object) is decremented; nodes whose count drops below 1 clear their entries in the byte table
// 0x00b304d4 and the dword table 0x00b2f494, are unlinked, and are destroyed with 0x005ae990 and
// freed with 0x00446a60. Nodes that keep a positive count stay in the list.
// FUNCTION: GP4 0x005bb190
void __fastcall FUN_005bb190(Unknown_005bb190* self, void* /*edx*/) {
    Node_005bb190* prev = nullptr;
    Node_005bb190* node = self->Head00;
    while (node != nullptr) {
        self->Counts04[node->Id00] = self->Counts04[node->Id00] - 1;
        if (self->Counts04[node->Id00] > 0) {
            prev = node;
            node = node->Next08;
        } else {
            GP4_ARRAY(uint8_t, 0x00b304d4)[node->Id00] = 0;
            GP4_ARRAY(uint32_t, 0x00b2f494)[node->Id00] = 0;
            Node_005bb190* dead = node;
            if (prev != nullptr) {
                prev->Next08 = node->Next08;
            } else {
                self->Head00 = node->Next08;
            }
            node = node->Next08;
            if (dead != nullptr) {
                gp4::thiscall_<0x005ae990, void>(dead);
                gp4::cdecl_<0x00446a60, int>(dead);
            }
        }
    }
}
GP4_IMPL(0x005bb190, FUN_005bb190, "thiscall(ptr[0x40]:{0:nptr[0x10]:{0:u32[0..7], 8:nptr[0x10]:{0:u32[0..7], 8:nptr[0x10]:{0:u32[0..7], 8:u32{=0}}}}, 4*8/4:i32{=0,1,1,2,3}}) -> void")
