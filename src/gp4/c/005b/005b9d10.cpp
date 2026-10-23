#include <gp4/gp4.h>

struct Unknown_005b9d10_Node;

#pragma pack(push, 1)
struct Unknown_005b9d10_Node { uint32_t Value00; Unknown_005b9d10_Node* Next04; };
struct Unknown_005b9d10 { uint8_t Unknown00[0x84]; Unknown_005b9d10_Node* Head84; };
#pragma pack(pop)

// Pushes a new node holding `value` on the front of the singly linked list headed at +0x84: allocates
// 8 bytes with 0x00446a40, constructs it with 0x005bbae0 (clears both dwords), stores the value at +0 and
// the old head at +4, and makes it the new head (the companion of the list-emptying 0x005b9cc0). The
// original wraps the allocation in a compiler exception frame; a failed allocation is not checked
// (the null result is dereferenced, as in the accepted 0x005b7bf0).
// FUNCTION: GP4 0x005b9d10
void __fastcall FUN_005b9d10(Unknown_005b9d10* self, void* /*edx*/, uint32_t value) {
    auto* storage = gp4::cdecl_<0x00446a40, Unknown_005b9d10_Node*>(8u);
    auto* node = storage ? gp4::thiscall_<0x005bbae0, Unknown_005b9d10_Node*>(storage) : nullptr;
    node->Value00 = value;
    node->Next04 = self->Head84;
    self->Head84 = node;
}
GP4_IMPL(0x005b9d10, FUN_005b9d10, "thiscall(ptr[0x90]:bytes, u32) -> void")
