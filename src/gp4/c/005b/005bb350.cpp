#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bb350_Node { int32_t Value00; uint8_t Unknown04[8]; Unknown_005bb350_Node* Next0c; uint8_t Unknown10[0x10]; };
struct Unknown_005bb350 { uint8_t Unknown00[4]; Unknown_005bb350_Node* Current04; uint8_t Unknown08[0xf8]; };
#pragma pack(pop)

// Advances the cursor at +4 to the node linked at +0xc of the current node and returns that
// node's first dword; returns 0 and leaves the cursor when there is no current or next node.
// FUNCTION: GP4 0x005bb350
int32_t __fastcall FUN_005bb350(Unknown_005bb350* self, void* /*edx*/) {
    if (self->Current04 != nullptr) {
        Unknown_005bb350_Node* next = self->Current04->Next0c;
        if (next != nullptr) {
            self->Current04 = next;
            return next->Value00;
        }
    }
    return 0;
}
GP4_IMPL(0x005bb350, FUN_005bb350, "thiscall(ptr[0x40]:{4:nptr[0x40]:{0xc:nptr[0x40]:bytes}}) -> i32")
