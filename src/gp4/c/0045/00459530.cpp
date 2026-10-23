#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Entry_00459530 {
    uint8_t Unknown00[0x24];
    int32_t Key24;
    uint8_t Unknown28[0x40 - 0x28];
};
struct Group_00459530 {
    uint8_t Unknown00[0x170];
    uint32_t Count170;
    Entry_00459530* Entries174;
    uint8_t Unknown178[0x1cc - 0x178];
};
struct Unknown_00459530 {
    uint8_t Unknown00[0x1ec];
    uint32_t Count1ec;
    Group_00459530* Groups1f0;
};
#pragma pack(pop)

// For every group (0x1cc bytes each, Count1ec of them from Groups1f0) walks its entries (0x40 bytes each, Count170 of
// them, last to first); every entry whose key dword at +0x24 equals `key` gets `value` stored in its dword number
// `index`.
// FUNCTION: GP4 0x00459530
void __fastcall FUN_00459530(Unknown_00459530* self, void* /*edx*/, int32_t key, int32_t value, int32_t index) {
    for (uint32_t i = 0; i < self->Count1ec; i++) {
        Entry_00459530* entries = self->Groups1f0[i].Entries174;
        for (uint32_t n = self->Groups1f0[i].Count170; n != 0; n--) {
            if (entries[n - 1].Key24 == key) {
                reinterpret_cast<int32_t*>(&entries[n - 1])[index] = value;
            }
        }
    }
}
GP4_IMPL(0x00459530, FUN_00459530, "thiscall(ptr[0x200]:{0x1ec:u32{=0,1,2,3}, 0x1f0:ptr[0x600]:{0x170*3/0x1cc:u32{=0,1,2}, 0x174*3/0x1cc:ptr[0xc0]:{0x24*2/0x40:i32{=1,2,3}}}}, i32{=1,2,3}, i32, i32[0..15]) -> void")
