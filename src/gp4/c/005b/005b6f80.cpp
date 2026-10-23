#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Item_005b6f80 {
    uint8_t Unknown00[0x20];
    uint32_t Value20;
};
struct Unknown_005b6f80 {
    uint8_t Unknown00[8];
    Item_005b6f80* Item08;
};
#pragma pack(pop)

// Releases the item at +8: registers a record of kind 0xc for its value at +0x20 (0x005b7bf0, called with
// ecx = the object 0x00b2ea18), steps the list at 0x00b36aa0 on (0x005bb350), runs 0x005c1250 on the item
// and clears the pointer. Does nothing when no item is set.
// FUNCTION: GP4 0x005b6f80
void __fastcall FUN_005b6f80(Unknown_005b6f80* self, void* /*edx*/) {
    Item_005b6f80* item = self->Item08;
    if (item != nullptr) {
        gp4::thiscall_<0x005b7bf0, uint32_t>(reinterpret_cast<void*>(0x00b2ea18), 0xcu, item->Value20, 0u, 0u, 0u);
        gp4::thiscall_<0x005bb350, int32_t>(reinterpret_cast<void*>(0x00b36aa0));
        gp4::thiscall_<0x005c1250, void>(self->Item08);
        self->Item08 = nullptr;
    }
}
GP4_IMPL(0x005b6f80, FUN_005b6f80, "thiscall(ptr[0x10]:{8:nptr[0x100]:{0x18:nptr[0x20]:{0:ptr[0x40]:{0x1c:u32{=0x005ceea0}}, 0xc:nptr[0x20]:{0:ptr[0x40]:{0x1c:u32{=0x005ceea0}}, 0xc:u32{=0}}}, 0x20:u32}}) -> void; gfields={0x00b36aa4:nptr[0x40]:{0xc:nptr[0x40]:bytes}}")
