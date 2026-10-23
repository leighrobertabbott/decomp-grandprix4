#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004710c0 {
    uint8_t Unknown00[0x9c9];
    uint8_t Flag9c9;
    uint8_t Flag9ca;
    uint8_t Unknown9cb[0xa24 - 0x9cb];
    uint8_t Flaga24;
    uint8_t Flaga25;
    uint8_t Unknowna26[0xa57 - 0xa26];
    uint8_t Flaga57;
    uint8_t Flaga58;
    uint8_t Flaga59;
};
#pragma pack(pop)

// Sets the flag bytes +0xa57, +0xa24 and +0x9c9 to 1 and the bytes +0xa58, +0xa59, +0xa25 and +0x9ca to 0.
// FUNCTION: GP4 0x004710c0
void __fastcall FUN_004710c0(Unknown_004710c0* self, void* /*edx*/) {
    self->Flaga57 = 1;
    self->Flaga58 = 0;
    self->Flaga59 = 0;
    self->Flaga24 = 1;
    self->Flaga25 = 0;
    self->Flag9c9 = 1;
    self->Flag9ca = 0;
}
GP4_IMPL(0x004710c0, FUN_004710c0, "thiscall(ptr[0xa68]:bytes) -> void")
