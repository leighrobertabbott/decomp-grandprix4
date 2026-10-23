#include <gp4/gp4.h>

typedef void*(__stdcall* GetProcessHeap_t)();
typedef void*(__stdcall* HeapAlloc_t)(void* heap, uint32_t flags, uint32_t bytes);

#pragma pack(push, 1)
struct Unknown_004523d0 {
    uint8_t Unknown000[0x23c];
    uint8_t Flag23c;              // +0x23c: record the 16-byte entries
    uint8_t Unknown23d[0x298 - 0x23d];
    int32_t Index298;             // +0x298: last index passed in
    uint8_t Unknown29c[4];
    float* Records2a0;            // +0x2a0: 16-byte records (allocated on demand, 4,800,000 bytes)
    int32_t Count2a4;             // +0x2a4: number of calls / record index
    int32_t Starts2a8[32];        // +0x2a8: Count2a4 at the first call with each index
    uint8_t Flag328;              // +0x328: record the points and the bounding box
};
#pragma pack(pop)

// Per-call recorder: when the index changes, remembers the current count for it. With Flag23c set,
// stores (p[6], p[3], p[4], p[5]) as record Count2a4 of a 4,800,000-byte heap block (allocated on
// first use). With Flag328 set and fewer than 300000 points in the global list 0x009fb0c0
// (3,600,000-byte block, count 0x009fb0c8), appends (p[0], p[1], p[2]) and widens the bounding box
// min/max x, y, z at 0x0063ede4..0x0063edf8. Increments and returns Count2a4.
// FUNCTION: GP4 0x004523d0
int32_t __fastcall FUN_004523d0(Unknown_004523d0* self, void* /*edx*/, int32_t index, int32_t unused1,
                                int32_t unused2, const float* p, int32_t unused4) {
    (void)unused1;
    (void)unused2;
    (void)unused4;
    if (index != self->Index298) {
        self->Starts2a8[index] = self->Count2a4;
        self->Index298 = index;
    }
    if (self->Flag23c != 0) {
        if (self->Records2a0 == nullptr)
            self->Records2a0 = static_cast<float*>(
                GP4_IAT(HeapAlloc_t, 0x005f02a8)(GP4_IAT(GetProcessHeap_t, 0x005f02a4)(), 0, 4800000));
        if (self->Records2a0 != nullptr) {
            uint32_t* rec = reinterpret_cast<uint32_t*>(self->Records2a0 + self->Count2a4 * 4);
            const uint32_t* bits = reinterpret_cast<const uint32_t*>(p);
            rec[0] = bits[6];
            rec[1] = bits[3];
            rec[2] = bits[4];
            rec[3] = bits[5];
        }
    }
    if (self->Flag328 != 0) {
        float*& points = GP4_GLOBAL(float*, 0x009fb0c0);
        uint32_t& count = GP4_GLOBAL(uint32_t, 0x009fb0c8);
        if (points == nullptr)
            points = static_cast<float*>(
                GP4_IAT(HeapAlloc_t, 0x005f02a8)(GP4_IAT(GetProcessHeap_t, 0x005f02a4)(), 0, 3600000));
        if (count < 300000u) {
            const uint32_t* bits = reinterpret_cast<const uint32_t*>(p);
            uint32_t* pt = reinterpret_cast<uint32_t*>(points + count * 3);
            pt[0] = bits[0];
            pt[1] = bits[1];
            pt[2] = bits[2];
            float& minX = GP4_GLOBAL(float, 0x0063ede4);
            float& maxX = GP4_GLOBAL(float, 0x0063ede8);
            float& minY = GP4_GLOBAL(float, 0x0063edec);
            float& maxY = GP4_GLOBAL(float, 0x0063edf0);
            float& minZ = GP4_GLOBAL(float, 0x0063edf4);
            float& maxZ = GP4_GLOBAL(float, 0x0063edf8);
            if (p[0] > maxX) maxX = p[0];
            if (p[1] > maxY) maxY = p[1];
            if (p[2] > maxZ) maxZ = p[2];
            if (p[0] < minX) minX = p[0];
            if (p[1] < minY) minY = p[1];
            if (p[2] < minZ) minZ = p[2];
            count++;
        }
    }
    return ++self->Count2a4;
}
GP4_IMPL(0x004523d0, FUN_004523d0, "thiscall(ptr[0x340]:{0x23c:u8{=0,1}, 0x298:i32{=0,1,2,31}, 0x2a0:nptr[0x200]:bytes, 0x2a4:i32[0..15], 0x328:u8{=0,1}}, i32{=0,1,2,31}, i32, i32, ptr[0x20]:f32, i32) -> i32; gfields={0x009fb0c0:nptr[0x40]:bytes, 0x009fb0c8:u32{=0,1,2,300000,0xffffffff}, 0x0063ede4*6/4:f32}")
