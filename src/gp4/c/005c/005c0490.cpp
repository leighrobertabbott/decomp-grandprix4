#include <gp4/gp4.h>

struct Unknown_005c0490_Node;
typedef int32_t(__fastcall* Unknown_005c0490_Destroy)(Unknown_005c0490_Node* self, void* edx, int32_t flag);

#pragma pack(push, 1)
struct Unknown_005c0490_Node {
    const uint32_t* Vptr00;
    uint8_t Unknown04[8];
    Unknown_005c0490_Node* Next0c;
    uint8_t Unknown10[0x20];
    uint32_t Type30;
};
struct Unknown_005c0490 {
    uint8_t Unknown00[0xc];
    void* Owned0c;
    uint8_t Unknown10[8];
    Unknown_005c0490_Node* Head18;
    uint8_t Unknown1c[4];
    uint32_t Slot20;
};
#pragma pack(pop)

// Clears the global slot 0x00b35afc[Slot20], then walks the singly linked list at +0x18 (next pointer at +0xc,
// type dword at +0x30) and deletes every node of type 1..12, 14, 15 or 16 through its first virtual method
// (vtable +0, argument 1: the scalar deleting destructor); other types are skipped. The next pointer is read
// before the call. Finally clears +0x18 and, when +0xc holds an object, releases it (thunk 0x005d1dc0, then
// HeapFree through 0x00446a60).
// FUNCTION: GP4 0x005c0490
void __fastcall FUN_005c0490(Unknown_005c0490* self, void* /*edx*/) {
    Unknown_005c0490_Node* node = self->Head18;
    GP4_ARRAY(uint32_t, 0x00b35afc)[self->Slot20] = 0;
    while (node != nullptr) {
        Unknown_005c0490_Node* next = node->Next0c;
        const uint32_t kind = node->Type30 - 1;
        if (kind <= 0xf && kind != 0xc) {
            Unknown_005c0490_Destroy destroy = reinterpret_cast<Unknown_005c0490_Destroy>(node->Vptr00[0]);
            destroy(node, const_cast<uint32_t*>(node->Vptr00), 1);
        }
        node = next;
    }
    void* owned = self->Owned0c;
    self->Head18 = nullptr;
    if (owned != nullptr) {
        gp4::thiscall_<0x005d1dc0, void>(owned);
        gp4::cdecl_<0x00446a60, int32_t>(owned);
    }
}
GP4_IMPL(0x005c0490, FUN_005c0490, "thiscall(ptr[0x40]:{0xc:nptr[0x20]:{0xc:nptr[0x180]+4:{0:u32[0..3]}}, 0x18:nptr[0x80]:{0:ptr[0x10]:{0:u32{=0x005a9d70}}, 0x30:u32{=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,0xffffffff}, 0xc:nptr[0x80]:{0:ptr[0x10]:{0:u32{=0x005a9d70}}, 0x30:u32{=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,0xffffffff}, 0xc:nptr[0x80]:{0:ptr[0x10]:{0:u32{=0x005a9d70}}, 0x30:u32{=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,0xffffffff}}}}, 0x20:u32[0..15]}) -> void")
