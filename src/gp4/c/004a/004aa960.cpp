#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004aa960 {
    uint32_t Key00;
    float Value04;
    uint8_t Unknown08[0x65];
    uint8_t Flag6d;
};
#pragma pack(pop)

// Three-way comparator (qsort-style): entries flagged at +0x6d sort first, then entries whose key at +0
// equals the global 0x00a64f20, then ascending by the float at +4.
// FUNCTION: GP4 0x004aa960
int __cdecl FUN_004aa960(const Unknown_004aa960* a, const Unknown_004aa960* b) {
    if (a->Flag6d != 0) return -1;
    if (b->Flag6d != 0) return 1;
    uint32_t special = GP4_GLOBAL(uint32_t, 0x00a64f20);
    if (a->Key00 == special) return -1;
    if (b->Key00 == special) return 1;
    if (a->Value04 < b->Value04) return -1;
    if (a->Value04 > b->Value04) return 1;
    return 0;
}
GP4_IMPL(0x004aa960, FUN_004aa960,
         "cdecl(ptr[0x80]:{0:u32{=0,1,2}, 4:u32{=0x3f800000,0x40000000,0xbf800000,0x7fc00000,0x00000000}, 0x6d:u8{=0,0,0,1}}, "
         "ptr[0x80]:{0:u32{=0,1,2}, 4:u32{=0x3f800000,0x40000000,0xbf800000,0x7fc00000,0x00000000}, 0x6d:u8{=0,0,0,1}}) -> i32; "
         "gfields={0x00a64f20:u32{=0,1,2}}")
