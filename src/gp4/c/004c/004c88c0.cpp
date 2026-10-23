#include <gp4/gp4.h>

#pragma pack(push, 1)
// Six-float record filled from a preset table (callers copy it into their object afterwards).
struct Unknown_004c88c0 {
    float Unknown00;
    float Unknown04;
    float Unknown08;
    float Unknown0c;
    float Unknown10;
    float Unknown14;
};
#pragma pack(pop)

// Fills the six floats at out with preset number kind (0..11); any other kind leaves out
// untouched. A member function: both callers pass the object in ecx, but it is not used.
// FUNCTION: GP4 0x004c88c0
void __fastcall FUN_004c88c0(void* self, void* /*edx*/, Unknown_004c88c0* out, uint32_t kind) {
    (void)self;
    switch (kind) {
    case 0:
        out->Unknown08 = 0.05f;
        out->Unknown00 = 1.0f;
        break;
    case 1:
        out->Unknown08 = 0.07f;
        out->Unknown00 = 0.97f;
        out->Unknown0c = 0.2f;
        out->Unknown10 = 0.2f;
        out->Unknown14 = 0.0f;
        out->Unknown04 = 0.0f;
        return;
    case 2:
        out->Unknown08 = 0.1f;
        out->Unknown00 = 0.95f;
        out->Unknown0c = 0.3f;
        out->Unknown10 = 0.3f;
        out->Unknown14 = 0.0f;
        out->Unknown04 = 0.0f;
        return;
    case 3:
        out->Unknown08 = 0.15f;
        out->Unknown00 = 0.9f;
        out->Unknown0c = 0.4f;
        out->Unknown10 = 0.4f;
        out->Unknown14 = 0.0f;
        out->Unknown04 = 0.0f;
        return;
    case 4:
        out->Unknown08 = 0.2f;
        out->Unknown00 = 0.85f;
        out->Unknown0c = 0.6f;
        out->Unknown10 = 0.5f;
        out->Unknown14 = 0.0f;
        out->Unknown04 = 0.0f;
        return;
    case 5:
        out->Unknown08 = 0.25f;
        out->Unknown00 = 0.82f;
        out->Unknown04 = 0.4f;
        out->Unknown0c = 0.8f;
        out->Unknown14 = 0.4f;
        out->Unknown10 = 0.6f;
        return;
    case 6:
        out->Unknown08 = 0.4f;
        out->Unknown00 = 0.8f;
        out->Unknown0c = 0.9f;
        out->Unknown14 = 0.6f;
        out->Unknown10 = 0.7f;
        out->Unknown04 = 0.7f;
        return;
    case 7:
        out->Unknown08 = 0.5f;
        out->Unknown00 = 0.75f;
        out->Unknown0c = 0.9f;
        out->Unknown14 = 0.8f;
        out->Unknown10 = 0.85f;
        out->Unknown04 = 0.9f;
        return;
    case 8:
        out->Unknown08 = 0.6f;
        out->Unknown00 = 0.7f;
        out->Unknown0c = 0.99f;
        out->Unknown10 = 0.95f;
        out->Unknown14 = 0.99f;
        out->Unknown04 = 0.99f;
        return;
    case 9:
        out->Unknown08 = 0.3f;
        out->Unknown00 = 0.7f;
        out->Unknown0c = 0.8f;
        out->Unknown14 = 0.5f;
        out->Unknown10 = 0.6f;
        out->Unknown04 = 0.7f;
        return;
    case 10:
        out->Unknown08 = 0.1f;
        out->Unknown00 = 0.95f;
        out->Unknown04 = 1.0f;
        out->Unknown0c = 0.3f;
        out->Unknown14 = 0.0f;
        out->Unknown10 = 0.3f;
        return;
    case 11:
        out->Unknown08 = 0.5f;
        out->Unknown00 = 0.85f;
        break;
    default:
        return;
    }
    out->Unknown0c = 0.1f;
    out->Unknown10 = 0.0f;
    out->Unknown14 = 0.0f;
    out->Unknown04 = 0.0f;
}
GP4_IMPL(0x004c88c0, FUN_004c88c0,
         "thiscall(ptr[0x10]:bytes, ptr[0x20]:bytes, u32{=0,1,2,3,4,5,6,7,8,9,10,11,12,0xffffffff,0x80000000}) -> void")
