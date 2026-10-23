#include <gp4/gp4.h>

struct Unknown_005c1200_Node;

#pragma pack(push, 1)
struct Unknown_005c1200_Node {
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    uint8_t Unknown04[8];
    Unknown_005c1200_Node* Next0c;
    uint8_t Unknown10[0x40];
    uint32_t Mask50;
};
struct Unknown_005c1200 {
    uint8_t Unknown00[0x18];
    Unknown_005c1200_Node* Head18;
};
#pragma pack(pop)

// Walks the linked list headed at +0x18 (next link at +0xc of each node) and calls virtual method 2 (vtable
// +8) of every node whose mask at +0x50 does not intersect the global mask 0x009ed5b4.
// FUNCTION: GP4 0x005c1200
void __fastcall FUN_005c1200(Unknown_005c1200* self, void* /*edx*/) {
    for (Unknown_005c1200_Node* node = self->Head18; node != nullptr; node = node->Next0c) {
        if ((GP4_GLOBAL(uint32_t, 0x009ed5b4) & node->Mask50) == 0) {
            node->Slot2();
        }
    }
}
GP4_IMPL(0x005c1200, FUN_005c1200, "thiscall(ptr[0x40]:{0x18:nptr[0x60]:{0:ptr[0x40]:{8:u32{=0x005cb4c0}}, 0xc:nptr[0x60]:{0:ptr[0x40]:{8:u32{=0x005cb4c0}}, 0xc:nptr[0x60]:{0:ptr[0x40]:{8:u32{=0x005cb4c0}}, 0xc:u32{=0}, 0x50:u32{=0,1,2,4}}, 0x50:u32{=0,1,2,4}}, 0x50:u32{=0,1,2,4}}}) -> void; gfields={0x009ed5b4:u32{=0,1,2,4}}")
