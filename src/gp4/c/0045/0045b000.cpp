#include <gp4/gp4.h>

typedef void*(__stdcall* GetProcessHeap_t)();
typedef int(__stdcall* HeapFree_t)(void* heap, uint32_t flags, void* mem);
typedef void*(__stdcall* HeapAlloc_t)(void* heap, uint32_t flags, uint32_t bytes);

#pragma pack(push, 1)
struct Unknown_0045b000_Record {
    uint32_t Flags00;
    uint8_t Unknown04[0x10];
};

struct Unknown_0045b000 {
    uint8_t Unknown00[8];
    Unknown_0045b000_Record** Records08;  // pointer to a pointer to an array of 0x14-byte records
    int32_t RecordIndex0c;
    int32_t Value10;
    int32_t Count14;
    void* Buffer18;  // process-heap block of Count14 dwords
};
#pragma pack(pop)

// Stores the value at +0x10, frees the heap block at +0x18, then stores the new count at +0x14 and, when it
// is non-zero, flags the selected record (bit 8) and allocates a new block of count dwords from the process
// heap. Returns the block pointer (null when the count is zero).
// FUNCTION: GP4 0x0045b000
void* __fastcall FUN_0045b000(Unknown_0045b000* self, void* /*edx*/, int32_t value, int32_t count) {
    self->Value10 = value;
    void* buffer = self->Buffer18;
    if (buffer != nullptr) {
        GP4_IAT(HeapFree_t, 0x005f02a0)(GP4_IAT(GetProcessHeap_t, 0x005f02a4)(), 0, buffer);
    }
    self->Buffer18 = nullptr;
    self->Count14 = count;
    if (count != 0) {
        Unknown_0045b000_Record* record = *self->Records08 + self->RecordIndex0c;
        record->Flags00 |= 8;
        self->Buffer18 =
            GP4_IAT(HeapAlloc_t, 0x005f02a8)(GP4_IAT(GetProcessHeap_t, 0x005f02a4)(), 0, (uint32_t)self->Count14 << 2);
    }
    return self->Buffer18;
}
GP4_IMPL(0x0045b000, FUN_0045b000,
         "thiscall(ptr[0x20]:{8:ptr[0x10]:{0:ptr[0x60]:bytes}, 0xc:i32[0..3], 0x18:nptr[0x20]:bytes}, i32, i32{=0,1,2,5,16,64}) -> u32")
