#include <gp4/gp4.h>

typedef void*(__stdcall* GetProcessHeap_t)(void);
typedef void*(__stdcall* HeapAlloc_t)(void* heap, uint32_t flags, uint32_t bytes);
typedef int(__stdcall* HeapFree_t)(void* heap, uint32_t flags, void* mem);

#pragma pack(push, 1)
// Same object as the one rebuilt by 0x004e1d40 (both called from 0x004e0fc0).
struct Unknown_004e1f10 {
    int32_t Unknown00;
    int32_t Unknown04;
    int32_t Unknown08;
    int32_t Unknown0c;
    int32_t Unknown10;
    uint8_t Unknown14[4];
    int32_t Count18;       // number of dwords in the block at +0x1c
    int32_t* Block1c;      // heap block of Count18 dwords
    uint32_t Unknown20;
    uint32_t Unknown24;
    uint32_t Unknown28;
    uint32_t Unknown2c;
    float Unknown30;
    float Unknown34;
    float Unknown38;
    float Unknown3c;
    int32_t Count40;       // element count of the blocks at +0x44/+0x48/+0x4c
    uint32_t* Block44;     // Count40 + 1 dwords
    uint32_t* Block48;     // 0x10 bytes
    uint32_t* Block4c;     // (Count40 + 1) 16-byte records
};
#pragma pack(pop)

static inline void* Heap_Alloc(uint32_t bytes) {
    void* heap = GP4_IAT(GetProcessHeap_t, 0x005f02a4)();
    return GP4_IAT(HeapAlloc_t, 0x005f02a8)(heap, 0, bytes);
}

// Two-segment variant of 0x004e1d40: rebuilds the object's heap blocks (a two-dword block
// {a6, a7}, one 16-byte pair copied from +0x20/+0x24, a zeroed two-dword block) and fills the
// two 16-byte records at +0x4c with the D3DX routine 0x0055d941 applied to a 4x4 matrix built
// first from the floats at +0x30/+0x34, then from a2/a3 (stored at +0x38/+0x3c).
// FUNCTION: GP4 0x004e1f10
void __stdcall FUN_004e1f10(Unknown_004e1f10* self, int32_t a1, uint32_t a2, uint32_t a3,
                            int32_t a4, int32_t a5, int32_t a6, int32_t a7, int32_t a8,
                            int32_t a9) {
    (void)a1; (void)a4; (void)a5; (void)a9;
    float m[16];
    const uint32_t x30 = *(const uint32_t*)&self->Unknown30;
    float neg34 = -self->Unknown34;
    m[0] = neg34;
    m[10] = neg34;
    m[14] = 0.0f;
    *(uint32_t*)&m[2] = x30;
    m[8] = -self->Unknown30;
    m[13] = 0.0f;
    m[12] = 0.0f;
    m[11] = 0.0f;
    m[9] = 0.0f;
    m[7] = 0.0f;
    m[6] = 0.0f;
    m[4] = 0.0f;
    m[3] = 0.0f;
    m[1] = 0.0f;
    m[15] = 1.0f;
    m[5] = 1.0f;

    if (self->Block1c != 0) {
        void* mem = self->Block1c;
        void* heap = GP4_IAT(GetProcessHeap_t, 0x005f02a4)();
        GP4_IAT(HeapFree_t, 0x005f02a0)(heap, 0, mem);
        self->Block1c = 0;
    }
    self->Count18 = 2;
    int32_t* pair = (int32_t*)Heap_Alloc(8);
    self->Block1c = pair;
    pair[0] = a6;
    self->Block1c[1] = a7;
    self->Unknown28 = self->Unknown20;
    self->Unknown2c = self->Unknown24;
    *(uint32_t*)&self->Unknown38 = a2;
    *(uint32_t*)&self->Unknown3c = a3;
    self->Count40 = 1;
    self->Block48 = (uint32_t*)Heap_Alloc(0x10);
    self->Block44 = (uint32_t*)Heap_Alloc(self->Count40 * 4 + 4);
    self->Block4c = (uint32_t*)Heap_Alloc((self->Count40 + 1) * 0x10);
    self->Block48[0] = self->Unknown20;
    self->Block48[1] = self->Unknown24;
    self->Block48[2] = self->Block48[0];
    self->Block48[3] = self->Block48[1];
    self->Block44[0] = 0;
    self->Block44[1] = 0;
    gp4::stdcall_<0x0055d941, void*>(self->Block4c, m);

    float neg3c = -self->Unknown3c;
    m[0] = neg3c;
    m[10] = neg3c;
    m[8] = -self->Unknown38;
    *(uint32_t*)&m[2] = *(const uint32_t*)&self->Unknown38;
    gp4::stdcall_<0x0055d941, void*>(self->Block4c + 4, m);

    self->Unknown10 = self->Unknown0c + 1;
    if (self->Block1c[0] < 1000) {
        self->Unknown08 = a8 * 100000 + self->Unknown04;
    } else {
        self->Unknown08 = a8 * 100000 + self->Unknown04;
    }
}
GP4_IMPL(0x004e1f10, FUN_004e1f10,
         "stdcall(ptr[0x58]:{*bytes, 0x1c:nptr[8]:bytes, 0x30:f32, 0x34:f32}, i32, f32, f32, i32, i32, i32{999,1000,1001,0,-1,0x7fffffff}, i32, i32, i32) -> void")
