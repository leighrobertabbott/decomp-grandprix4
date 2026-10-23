#include <gp4/gp4.h>
#include <gp4/x87.h>

struct Voice_005aada0;
typedef int32_t(__fastcall* VoiceSlot_005aada0)(Voice_005aada0* self, void* edx, uint32_t first, uint32_t second);

#pragma pack(push, 1)
struct Voice_005aada0 { const uint32_t* Vptr00; };
struct Unknown_005aada0 {
    uint8_t Unknown00[0x1c];
    Voice_005aada0* Voice1c;
    uint8_t Unknown20[0x34];
    uint16_t Word54;
    uint8_t Flag56;
    uint8_t Unknown57;
    uint32_t Value58;
    uint8_t Unknown5c[0x16];
    uint8_t Flag72;
    uint8_t Unknown73[3];
    uint8_t Flag76;
    uint8_t Unknown77[0x25];
    float Scale9c;
};
#pragma pack(pop)

// Stores the value at +0x58. When the flag at +0x72 is 1 the value becomes
// ftol((double)(unsigned)value * scale at +0x9c) (the product stays on the x87 stack and goes to the
// CRT's float-to-int routine 0x005daabc). When the flag at +0x56 is 1 the voice object at +0x1c gets
// the virtual call at vtable +0x90 (flag at +0x76 is 1) or +0x8c, with the word at +0x54 merged into
// the low half of the (otherwise unchanged) value as its first stack argument; returns 0.
// FUNCTION: GP4 0x005aada0
int32_t __fastcall FUN_005aada0(Unknown_005aada0* self, void* /*edx*/, uint32_t value) {
    using namespace gp4::x87;
    self->Value58 = value;
    if (self->Flag72 == 1) {
        gp4::Regs c = {};
        c.st_in = 1;
        set_in_st(c, 0, ext_i64((int64_t)value) * ext_f32(self->Scale9c));
        gp4::call_regs(0x005daabc, c);
        value = c.eax;
    }
    if (self->Flag56 == 1) {
        Voice_005aada0* voice = self->Voice1c;
        const uint32_t* vtable = voice->Vptr00;
        const uint32_t first = (value & 0xffff0000u) | self->Word54;
        if (self->Flag76 == 1) {
            ((VoiceSlot_005aada0)vtable[0x90 / 4])(voice, (void*)vtable, first, value);
        } else {
            ((VoiceSlot_005aada0)vtable[0x8c / 4])(voice, (void*)vtable, first, value);
        }
    }
    return 0;
}
GP4_IMPL(0x005aada0, FUN_005aada0, "thiscall(ptr[0x100]:{0x1c:ptr[0x100]:{0:ptr[0xa0]:{0x8c:u32{=0x005bc6e0,0x005a82a0}, 0x90:u32{=0x005bc6e0,0x005a82a0}}}, 0x54:u16, 0x56:u8{=0,1,1}, 0x72:u8{=0,1}, 0x76:u8{=0,1}, 0x9c:f32[-4..4]}, u32{0,1,2,3,100,0x10001,0xffff0003,0xffffffff}) -> i32")
