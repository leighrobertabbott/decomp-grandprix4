#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a7ab0 {
    const uint32_t* Vptr00;
    uint16_t Index04;
    uint16_t Count06;
    uint32_t* Dwords08;
    uint16_t* Words0c;
};
#pragma pack(pop)

// Constructor: stores the vtable pointer 0x005f9a10 and the entry count (low word of the argument, +6),
// allocates count*4 bytes at +8 and count*2 bytes at +0xc with 0x00446a40, clears +4 and zeroes every
// entry of both arrays. Returns the object.
// FUNCTION: GP4 0x005a7ab0
Unknown_005a7ab0* __fastcall FUN_005a7ab0(Unknown_005a7ab0* self, void* /*edx*/, uint32_t count) {
    self->Count06 = static_cast<uint16_t>(count);
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005f9a10);
    self->Dwords08 = gp4::cdecl_<0x00446a40, uint32_t*>((count & 0xffffu) << 2);
    self->Words0c = gp4::cdecl_<0x00446a40, uint16_t*>(static_cast<uint32_t>(self->Count06) * 2);
    uint16_t i = 0;
    self->Index04 = 0;
    if (self->Count06 != 0) {
        do {
            uint32_t entry = i;
            i++;
            self->Dwords08[entry] = 0;
            self->Words0c[entry] = 0;
        } while (i < self->Count06);
    }
    return self;
}
GP4_IMPL(0x005a7ab0, FUN_005a7ab0, "thiscall(ptr[0x20]:bytes, u32[0..40]) -> u32")
