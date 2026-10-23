#include <gp4/gp4.h>
#pragma pack(push, 1)
struct Unknown_005a93c0 { uint8_t Unknown00[0x13c]; uint32_t Value13c; uint32_t Value140; uint32_t Value144; uint32_t Value148; uint32_t Value14c; uint32_t Value150; };
#pragma pack(pop)
// FUNCTION: GP4 0x005a93c0
int32_t __fastcall FUN_005a93c0(Unknown_005a93c0* self, void*, uint32_t* a, uint32_t* b, uint32_t* c, uint32_t* d, uint32_t* e, uint32_t* f) {
    *a = self->Value13c;
    *b = self->Value140;
    *c = self->Value144;
    *d = self->Value148;
    *e = self->Value14c;
    *f = self->Value150;
    return 0;
}
GP4_IMPL(0x005a93c0, FUN_005a93c0, "thiscall(ptr[0x158]:bytes, ptr[8]:bytes, ptr[8]:bytes, ptr[8]:bytes, ptr[8]:bytes, ptr[8]:bytes, ptr[8]:bytes) -> i32")
