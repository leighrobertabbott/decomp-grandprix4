#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cd250_Node {
    Unknown_005cd250_Node* Next00;
    uint8_t Unknown04[8];
    void* Buffer0c;
};
struct Unknown_005cd250 {
    Unknown_005cd250_Node* Head00;
};
#pragma pack(pop)

// Destroys the singly linked list headed at +0: for every node (next link at +0) runs the node
// destructor 0x005ccf00 (frees its buffer at +0xc) and frees the node itself (0x00446a60), then clears
// the head.
// FUNCTION: GP4 0x005cd250
void __fastcall FUN_005cd250(Unknown_005cd250* self, void* /*edx*/) {
    Unknown_005cd250_Node* node = self->Head00;
    if (node == nullptr) {
        self->Head00 = nullptr;
        return;
    }
    do {
        Unknown_005cd250_Node* next = node->Next00;
        if (node != nullptr) {
            gp4::thiscall_<0x005ccf00, void>(node);
            gp4::cdecl_<0x00446a60, int>(node);
        }
        node = next;
    } while (node != nullptr);
    self->Head00 = node;
}
GP4_IMPL(0x005cd250, FUN_005cd250, "thiscall(ptr[8]:{0:nptr[0x20]:{0:nptr[0x20]:{0:nptr[0x20]:{0:u32{=0}, 0xc:nptr[0x40]:bytes}, 0xc:nptr[0x40]:bytes}, 0xc:nptr[0x40]:bytes}}) -> void")
