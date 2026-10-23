#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004ed320_Entry { uint8_t Flag00; uint8_t Flag01; uint8_t Unknown02[0x46]; };
struct Unknown_004ed320 { uint8_t Unknown00[0x26b0]; Unknown_004ed320_Entry Entries26b0[0x15f]; };
#pragma pack(pop)

// Resets the renderer-side table: clears the first two bytes of each of the 0x15f 0x48-byte entries at
// +0x26b0 and resets twelve globals at 0x00a97bd0..0x00a97bfa (dwords/words/bytes to 0, or -1 / 0xffff /
// 0xff for the "none" markers).
// FUNCTION: GP4 0x004ed320
void __fastcall FUN_004ed320(Unknown_004ed320* self, void* /*edx*/) {
    Unknown_004ed320_Entry* entry = self->Entries26b0;
    int count = 0x15f;
    do {
        entry->Flag01 = 0;
        entry->Flag00 = 0;
        entry++;
        count--;
    } while (count != 0);
    GP4_GLOBAL(uint32_t, 0x00a97bf0) = 0;
    GP4_GLOBAL(uint32_t, 0x00a97bd0) = 0xffffffffu;
    GP4_GLOBAL(uint32_t, 0x00a97bdc) = 0;
    GP4_GLOBAL(uint32_t, 0x00a97bf4) = 0;
    GP4_GLOBAL(uint32_t, 0x00a97bd4) = 0xffffffffu;
    GP4_GLOBAL(uint32_t, 0x00a97be0) = 0;
    GP4_GLOBAL(uint16_t, 0x00a97bf8) = 0;
    GP4_GLOBAL(uint16_t, 0x00a97bd8) = 0xffffu;
    GP4_GLOBAL(uint16_t, 0x00a97be4) = 0;
    GP4_GLOBAL(uint8_t, 0x00a97bfa) = 0;
    GP4_GLOBAL(uint8_t, 0x00a97bda) = 0xffu;
    GP4_GLOBAL(uint8_t, 0x00a97be6) = 0;
}
GP4_IMPL(0x004ed320, FUN_004ed320, "thiscall(ptr[0x8b50]:bytes) -> void; globals=fuzz:i32")
