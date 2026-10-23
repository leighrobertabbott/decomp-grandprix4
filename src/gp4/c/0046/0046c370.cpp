#include <gp4/gp4.h>
#include <gp4/x87.h>

#pragma pack(push, 1)
struct Entry_0046c370 {
    float Rate00;
    uint8_t Unknown04[8];
    uint32_t Frame0c;
    uint32_t Timer10;
};
struct Unknown_0046c370 {
    uint32_t Count00;
    uint32_t Limit04;
    uint8_t Unknown08[0x220];
    Entry_0046c370 Entries228[1];
};
#pragma pack(pop)

// Advances the frame counters of an animation set. When the enable byte at +0x354 is set, for each of the Count00
// entries (0x14 bytes each, from +0x228) whose rate float differs from the constant at 0x005f0420: adds `elapsed`
// to the entry's timer (+0x10); when the new timer exceeds __ftol(0x005f0770 / rate) (CRT 0x005daabc on the
// extended quotient) the timer restarts at 0 and the frame (+0xc) advances by one, wrapping to 0 at Limit04.
// The enable byte is at +0x354, beyond the entry array, so it is read through a byte pointer.
// FUNCTION: GP4 0x0046c370
void __fastcall FUN_0046c370(Unknown_0046c370* self, void* /*edx*/, uint32_t elapsed) {
    using namespace gp4::x87;
    if (*(reinterpret_cast<const uint8_t*>(self) + 0x354) == 0) {
        return;
    }
    for (uint32_t i = 0; i < self->Count00; i++) {
        Entry_0046c370* entry = &self->Entries228[i];
        if (entry->Rate00 != GP4_GLOBAL(float, 0x005f0420)) {
            const Ext period = ext_f32(GP4_GLOBAL(float, 0x005f0770)) / ext_f32(entry->Rate00);
            const uint32_t timer = entry->Timer10 + elapsed;
            entry->Timer10 = timer;
            gp4::Regs c = {};
            c.st_in = 1;
            set_in_st(c, 0, period);
            gp4::call_regs(0x005daabc, c);
            if (timer > c.eax) {
                entry->Timer10 = 0;
                const uint32_t frame = entry->Frame0c + 1;
                entry->Frame0c = frame;
                if (frame >= self->Limit04) {
                    entry->Frame0c = 0;
                }
            }
        }
    }
}
GP4_IMPL(0x0046c370, FUN_0046c370, "thiscall(ptr[0x370]:{0:u32{=0,1,2,3,4}, 4:u32{=1,2,3}, 0x228*4/0x14:f32, 0x234*4/0x14:u32[0..3], 0x238*4/0x14:u32[0..3000], 0x354:u8{=0,1,1,1}}, u32[0..3000]) -> void")
