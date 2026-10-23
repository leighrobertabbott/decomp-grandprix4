#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_00457790_Block {
    uint8_t* Items00;  // array of 0x14-byte items, a dword of flags at +0
};

struct Unknown_00457790_Entry {  // 0x34 bytes
    uint8_t Unknown00[8];
    Unknown_00457790_Block* Block08;
    int32_t ItemIndex0c;
    uint8_t Unknown10[0x24];
};

struct Unknown_00457790 {
    uint8_t Unknown00[0x1b0];
    int32_t Count1b0;
    Unknown_00457790_Entry* Entries1b4;
    uint8_t Unknown1b8[0x44];
    int32_t Current1fc;
};
#pragma pack(pop)

// Bit 4 of the first dword of the item selected by entry `index` (-1 = the current entry at +0x1fc,
// unchecked). When the entry table is missing or the index is out of range the result is the index with
// its low byte cleared.
// FUNCTION: GP4 0x00457790
uint32_t __fastcall FUN_00457790(Unknown_00457790* self, void* /*edx*/, int32_t index) {
    if (index == -1) {
        const Unknown_00457790_Entry* entry = self->Entries1b4 + self->Current1fc;
        return (*(const uint32_t*)(entry->Block08->Items00 + entry->ItemIndex0c * 0x14) >> 4) & 1;
    }
    const Unknown_00457790_Entry* entries = self->Entries1b4;
    if (entries != nullptr && index >= 0 && index < self->Count1b0) {
        const Unknown_00457790_Entry* entry = entries + index;
        return (*(const uint32_t*)(entry->Block08->Items00 + entry->ItemIndex0c * 0x14) >> 4) & 1;
    }
    return (uint32_t)index & 0xffffff00u;
}
GP4_IMPL(0x00457790, FUN_00457790,
         "thiscall(ptr[0x210]:{0x1b0:i32[0..4], 0x1b4:ptr[0xd8]:{8*4/0x34:ptr[0x20]:{0:ptr[0x100]:bytes}, 0xc*4/0x34:i32[0..5]}, 0x1fc:i32[0..3]}, i32{=-1,-2,0,1,2,3,4,5}) -> u32")
