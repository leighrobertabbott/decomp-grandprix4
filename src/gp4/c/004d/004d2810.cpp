#include <gp4/gp4.h>
#include <gp4/x87.h>

#pragma pack(push, 1)
struct Unknown_004d2810 {
    uint8_t Unknown00[0x6a];
    uint16_t Value6a;
    uint8_t Unknown6c[0xe];
    uint16_t Entries7a[9];
    void* Held8c;
};
#pragma pack(pop)

// Stores the word `value` in the table at +0x7a under the byte index `id`, derives the float
// (+0x6a word / value) * scale (0 when value is 0), then looks up entry 7 * id + 0xc of the object held at
// +0x8c (0x005ab750) and, when there is one, initialises it as a float event record (0x005ab5e0). `ret 8`.
// FUNCTION: GP4 0x004d2810
void __fastcall FUN_004d2810(Unknown_004d2810* self, void* /*edx*/, uint32_t id, uint32_t value) {
    const uint32_t index = id & 0xffu;
    const uint16_t word = static_cast<uint16_t>(value);
    (&self->Entries7a[0])[index] = word;
    float payload = 0.0f;
    if (word != 0) {
        const int32_t quotient = static_cast<int32_t>(self->Value6a) / static_cast<int32_t>(value & 0xffffu);
        payload = gp4::x87::narrow_f32(gp4::x87::ext_i32(quotient) * gp4::x87::ext_f32(GP4_GLOBAL(float, 0x005f0e98)));
    }
    void* entry = reinterpret_cast<void*>(gp4::thiscall_<0x005ab750, int32_t>(self->Held8c, index * 7 + 0xc));
    if (entry != nullptr) {
        gp4::thiscall_<0x005ab5e0, uint32_t>(entry, payload);
    }
}
GP4_IMPL(0x004d2810, FUN_004d2810,
         "thiscall(ptr[0x98]:{0x6a:u16, 0x8c:ptr[0x20]:{0x14:ptr[0x20]:{0:u32{=0x005f9c4c}, 4:u16, 6:u16[0..60], 8:ptr[0x100]:{0*64/4:nptr[0x100]:bytes}, 0xc:ptr[0x20]:bytes}}}, u32[0..5], u32{0,1,2,3,0x10000,0x1234,0xffff,0x7fff}) -> void")
