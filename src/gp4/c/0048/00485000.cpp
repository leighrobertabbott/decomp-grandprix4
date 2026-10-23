#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_00485000 {
    uint32_t Unknown00[16];  // sixteen dwords, probably a 4x4 matrix
};
#pragma pack(pop)

// Constructor-style setter: stores its sixteen stack arguments, in order, into the first 0x40 bytes of
// the object and returns the object.
// FUNCTION: GP4 0x00485000
Unknown_00485000* __fastcall FUN_00485000(Unknown_00485000* self, void* /*edx*/,
                                          uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3,
                                          uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7,
                                          uint32_t a8, uint32_t a9, uint32_t a10, uint32_t a11,
                                          uint32_t a12, uint32_t a13, uint32_t a14, uint32_t a15) {
    self->Unknown00[0] = a0;
    self->Unknown00[1] = a1;
    self->Unknown00[2] = a2;
    self->Unknown00[3] = a3;
    self->Unknown00[4] = a4;
    self->Unknown00[5] = a5;
    self->Unknown00[6] = a6;
    self->Unknown00[7] = a7;
    self->Unknown00[8] = a8;
    self->Unknown00[9] = a9;
    self->Unknown00[10] = a10;
    self->Unknown00[11] = a11;
    self->Unknown00[12] = a12;
    self->Unknown00[13] = a13;
    self->Unknown00[14] = a14;
    self->Unknown00[15] = a15;
    return self;
}
GP4_IMPL(0x00485000, FUN_00485000,
         "thiscall(ptr[0x100]:bytes, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32) -> i32")
