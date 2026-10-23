#include <gp4/gp4.h>

struct Unknown_005c1250_Node;
typedef void(__fastcall* Unknown_005c1250_Slot1c)(Unknown_005c1250_Node* self, void* /*edx*/);

#pragma pack(push, 1)
struct Unknown_005c1250_Node {
    const uint32_t* Vtable00;
    uint8_t Unknown04[8];
    Unknown_005c1250_Node* Next0c;
    uint8_t Unknown10[0x10];
};
struct Unknown_005c1250 {
    uint8_t Unknown00[0x18];
    Unknown_005c1250_Node* Head18;
    uint8_t Unknown1c[0xe4];
};
#pragma pack(pop)

// Walks the linked list headed at +0x18 (next link at +0xc of each node) and calls the virtual
// slot at vtable +0x1c of every node.
// FUNCTION: GP4 0x005c1250
void __fastcall FUN_005c1250(Unknown_005c1250* self, void* /*edx*/) {
    for (Unknown_005c1250_Node* node = self->Head18; node != nullptr; node = node->Next0c) {
        reinterpret_cast<Unknown_005c1250_Slot1c>(node->Vtable00[0x1c / 4])(node, nullptr);
    }
}
GP4_IMPL(0x005c1250, FUN_005c1250, "thiscall(ptr[0x40]:{0x18:nptr[0x20]:{0:ptr[0x40]:{0x1c:u32{=0x005ceea0}}, 0xc:nptr[0x20]:{0:ptr[0x40]:{0x1c:u32{=0x005ceea0}}, 0xc:nptr[0x20]:{0:ptr[0x40]:{0x1c:u32{=0x005ceea0}}, 0xc:u32{=0}}}}}) -> void")
