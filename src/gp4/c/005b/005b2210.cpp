#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b2210_Source { uint8_t Unknown00[8]; uint32_t Value08; };
struct Unknown_005b2210 {
    const uint32_t* Vptr00;
    uint8_t Unknown04[8];
    const uint32_t* Vptr0c;
    uint8_t Unknown10[8];
    uint16_t Value18;
    uint8_t Unknown1a[6];
    Unknown_005b2210_Source* Source20;
    uint32_t Value24;
    uint8_t Unknown28[0xd8];
};
#pragma pack(pop)

// Constructor: runs the base constructor 0x005ab660 with the 2nd and 3rd arguments, then stores the
// vtable pointers 0x005f9e9c (+0) and 0x005f9e94 (+0xc), the low word of the first argument (+0x18)
// and the source pointer (+0x20); +0x24 gets the dword at source+8, or 0 for a null source.
// Returns the object.
// FUNCTION: GP4 0x005b2210
Unknown_005b2210* __fastcall FUN_005b2210(Unknown_005b2210* self, void* /*edx*/, uint32_t word, uint32_t id, uint32_t value,
                                          Unknown_005b2210_Source* source) {
    gp4::thiscall_<0x005ab660, void>(self, id, value);
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005f9e9c);
    self->Vptr0c = GP4_ARRAY(const uint32_t, 0x005f9e94);
    self->Value18 = static_cast<uint16_t>(word);
    self->Source20 = source;
    if (source != nullptr) {
        self->Value24 = source->Value08;
        return self;
    }
    self->Value24 = 0;
    return self;
}
GP4_IMPL(0x005b2210, FUN_005b2210, "thiscall(ptr[0x100]:bytes, u32, i32, i32, nptr[0x10]:bytes) -> u32")
