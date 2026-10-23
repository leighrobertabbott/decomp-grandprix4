#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bb3d0_List {
    void* Head00;
};
struct Unknown_005bb3d0_Node {
    uint8_t Unknown00[4];
    Unknown_005bb3d0_List List04;
    Unknown_005bb3d0_Node* Next08;
};
struct Unknown_005bb3d0 {
    Unknown_005bb3d0_Node* Head00;
    Unknown_005bb3d0_Node* Tail04;
    uint8_t Unknown08[4];
    uint32_t Value0c;
};
#pragma pack(pop)

// Destroys the list of nodes headed at +0 (next link at +8): for every node clears its sub-list at +4
// (0x005cd250), runs the node destructor thunk 0x005bb410 and frees the node (0x00446a60); then clears the
// head and tail at +0/+4. The dword at +0xc is cleared in every case.
// FUNCTION: GP4 0x005bb3d0
void __fastcall FUN_005bb3d0(Unknown_005bb3d0* self, void* /*edx*/) {
    Unknown_005bb3d0_Node* node = self->Head00;
    if (node != nullptr) {
        do {
            Unknown_005bb3d0_Node* next = node->Next08;
            gp4::thiscall_<0x005cd250, void>(&node->List04);
            if (node != nullptr) {
                gp4::thiscall_<0x005bb410, void>(node);
                gp4::cdecl_<0x00446a60, int>(node);
            }
            node = next;
        } while (node != nullptr);
        self->Head00 = node;
        self->Tail04 = node;
    }
    self->Value0c = 0;
}
GP4_IMPL(0x005bb3d0, FUN_005bb3d0, "thiscall(ptr[0x10]:{0:nptr[0x20]:{4:nptr[0x20]:{0:nptr[0x20]:{0:u32{=0}, 0xc:nptr[0x40]:bytes}, 0xc:nptr[0x40]:bytes}, 8:nptr[0x20]:{4:nptr[0x20]:{0:u32{=0}, 0xc:nptr[0x40]:bytes}, 8:u32{=0}}}}) -> void")
