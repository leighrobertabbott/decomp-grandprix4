#include <gp4/gp4.h>
#include <gp4/x87.h>

typedef void*(__stdcall* GetProcessHeap_t)(void);
typedef void*(__stdcall* HeapAlloc_t)(void* heap, uint32_t flags, uint32_t bytes);

#pragma pack(push, 1)
// Same object as the one built by 0x004e1d40.
struct Unknown_004e1660 {
    int32_t Unknown00;
    int32_t Unknown04;
    int32_t Unknown08;
    int32_t Unknown0c;
    int32_t Unknown10;
    uint8_t Unknown14[4];
    int32_t Count18;       // number of dwords in the block at +0x1c
    int32_t* Block1c;
    float Unknown20;
    float Unknown24;
    float Unknown28;
    float Unknown2c;
    float Unknown30;
    float Unknown34;
    uint32_t Unknown38;
    uint32_t Unknown3c;
    int32_t Count40;       // element count of the blocks at +0x44/+0x48/+0x4c
    uint32_t* Block44;
    uint32_t* Block48;
    uint32_t* Block4c;
};
// 0x28-byte record of the table at +0x18 of `this` (same record as 0x004e4150's object).
struct Rec_004e1660 {
    int32_t Unknown00;
    int32_t Count04;       // vec3 count of Vec24
    uint8_t Unknown08[8];
    int32_t Unknown10;
    uint8_t Unknown14[0x10];
    float* Vec24;          // Count04 vec3s
};
struct Owner_004e1660 {
    uint8_t Unknown00[0x18];
    Rec_004e1660* Table18;
};
#pragma pack(pop)

static inline void* Heap_Alloc(uint32_t bytes) {
    void* heap = GP4_IAT(GetProcessHeap_t, 0x005f02a4)();
    return GP4_IAT(HeapAlloc_t, 0x005f02a8)(heap, 0, bytes);
}

// Sets up `obj` from record `index` of the owner's table: a one-dword block {index}, the last
// vec3 of the record rotated by the 4x4 matrix built from the floats at +0x30/+0x34 and offset
// by +0x20/+0x24 into +0x28/+0x2c, then the heap blocks at +0x44/+0x48/+0x4c (the last one
// twice the 16-byte result of the D3DX routine 0x0055d941 on that matrix).
// FUNCTION: GP4 0x004e1660
void __fastcall FUN_004e1660(Owner_004e1660* self, void* /*edx*/, Unknown_004e1660* obj,
                             int32_t index) {
    using namespace gp4::x87;
    if (obj->Block1c == 0) {
        obj->Block1c = (int32_t*)Heap_Alloc(4);
    }
    int32_t* block = obj->Block1c;
    obj->Count18 = 1;
    *block = index;

    float m[16];
    const uint32_t x30 = *(const uint32_t*)&obj->Unknown30;
    float neg34 = -obj->Unknown34;
    m[0] = neg34;
    m[10] = neg34;
    m[8] = -obj->Unknown30;
    Rec_004e1660* rec = &self->Table18[index];
    m[14] = 0.0f;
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
    *(uint32_t*)&m[2] = x30;

    float vx = rec->Vec24[rec->Count04 * 3 - 3];
    obj->Unknown28 = vx;
    float vz = rec->Vec24[rec->Count04 * 3 - 1];
    Ext p1 = ext_f32(m[8]) * ext_f32(vz);
    Ext p2 = ext_f32(vx) * ext_f32(m[0]);
    obj->Unknown38 = *(const uint32_t*)&obj->Unknown30;
    obj->Unknown3c = *(const uint32_t*)&obj->Unknown34;
    obj->Count40 = 2;
    float t = narrow_f32(p1 + p2);
    Ext p3 = ext_f32(vx) * ext_f32(m[2]);
    Ext p4 = ext_f32(vz) * ext_f32(m[10]);
    Ext s2 = p3 + p4;
    obj->Unknown28 = narrow_f32(ext_f32(t) + ext_f32(obj->Unknown20));
    obj->Unknown2c = narrow_f32(s2 + ext_f32(obj->Unknown24));

    obj->Block48 = (uint32_t*)Heap_Alloc(0x10);
    obj->Block44 = (uint32_t*)Heap_Alloc(obj->Count40 << 2);
    obj->Block4c = (uint32_t*)Heap_Alloc(obj->Count40 << 5);
    obj->Block48[0] = *(const uint32_t*)&obj->Unknown20;
    obj->Block48[1] = *(const uint32_t*)&obj->Unknown24;
    obj->Block48[2] = obj->Block48[0];
    obj->Block48[3] = obj->Block48[1];
    obj->Block44[0] = 0;
    obj->Block44[1] = 0;
    gp4::stdcall_<0x0055d941, void*>(obj->Block4c, m);

    uint32_t* q = obj->Block4c;
    q[4] = q[0];
    q[5] = q[1];
    q[6] = q[2];
    q[7] = q[3];
    obj->Unknown10 = obj->Unknown0c + 1;
    obj->Unknown08 = rec->Unknown10 + obj->Unknown04;
}
GP4_IMPL(0x004e1660, FUN_004e1660,
         "thiscall(ptr[0x20]:{0x18:ptr[0xa8]:{4*4/0x28:i32[1..4], 0x10*4/0x28:i32, 0x24*4/0x28:ptr[0x38]:f32}}, ptr[0x58]:{*bytes, 0x1c:nptr[8]:bytes, 0x20:f32, 0x24:f32, 0x28:f32, 0x2c:f32, 0x30:f32, 0x34:f32}, i32[0..3]) -> void")
