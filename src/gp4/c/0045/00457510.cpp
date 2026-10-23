#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_00457510_Block {
    uint8_t Unknown00[0x14];
    uint8_t* Items14;  // array of 0x24-byte items, a dword at +0
};

struct Unknown_00457510_Entry {  // 0x34 bytes
    uint8_t Unknown00[8];
    Unknown_00457510_Block* Block08;
    int32_t ItemIndex0c;
    uint8_t Unknown10[0x24];
};

struct Unknown_00457510 {
    uint8_t Unknown00[0x1b0];
    int32_t Count1b0;
    Unknown_00457510_Entry* Entries1b4;
    uint8_t Unknown1b8[0x44];
    int32_t Current1fc;
};
#pragma pack(pop)

// First dword of the item selected by entry `index` (-1 = the current entry at +0x1fc, unchecked); 0 when
// the entry table is missing or the index is out of range.
// FUNCTION: GP4 0x00457510
uint32_t __fastcall FUN_00457510(Unknown_00457510* self, void* /*edx*/, int32_t index) {
    if (index == -1) {
        const Unknown_00457510_Entry* entry = self->Entries1b4 + self->Current1fc;
        return *(const uint32_t*)(entry->Block08->Items14 + entry->ItemIndex0c * 0x24);
    }
    const Unknown_00457510_Entry* entries = self->Entries1b4;
    if (entries != nullptr && index >= 0 && index < self->Count1b0) {
        const Unknown_00457510_Entry* entry = entries + index;
        return *(const uint32_t*)(entry->Block08->Items14 + entry->ItemIndex0c * 0x24);
    }
    return 0;
}
GP4_IMPL(0x00457510, FUN_00457510,
         "thiscall(ptr[0x210]:{0x1b0:i32[0..4], 0x1b4:ptr[0xd8]:{8*4/0x34:ptr[0x20]:{0x14:ptr[0x100]:bytes}, 0xc*4/0x34:i32[0..5]}, 0x1fc:i32[0..3]}, i32{=-1,-2,0,1,2,3,4,5}) -> u32")
