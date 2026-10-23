#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cb5b0 {
    uint8_t Unknown00[4];
    uint32_t Value04;
    uint32_t Index08;
    uint8_t Unknown0c[0xc];
    int32_t Capacity18;
    int32_t Length1c;
    int32_t Limit20;
    uint16_t* Text24;
    uint8_t Unknown28[0xd8];
};
#pragma pack(pop)

// Widens the zero-terminated byte string (at most Capacity18 characters) into the UTF-16 buffer at +0x24, stores the
// length at +0x1c (lowering the limit at +0x20 to it when smaller) and queues the record (9, Index08, &Text24,
// table[Index08], Value04) with 0x005b7bf0, called with ecx = 0x00b2ea18 as the original does. The second stack
// argument is unused (`ret 8`).
// FUNCTION: GP4 0x005cb5b0
void __fastcall FUN_005cb5b0(Unknown_005cb5b0* self, void* /*edx*/, const uint8_t* text, int32_t /*unused*/) {
    int32_t i = 0;
    uint16_t* dst = self->Text24;
    if (self->Capacity18 > 0) {
        do {
            uint8_t ch = text[i];
            if (ch == 0) {
                break;
            }
            *dst = ch;
            dst = dst + 1;
            i = i + 1;
        } while (i < self->Capacity18);
    }
    self->Length1c = i;
    *dst = 0;
    if (self->Length1c < self->Limit20) {
        self->Limit20 = self->Length1c;
    }
    uint32_t index = self->Index08;
    gp4::Regs c = {};
    c.ecx = 0x00b2ea18;
    const uint32_t args[5] = {9u, index, reinterpret_cast<uint32_t>(&self->Text24), GP4_ARRAY(uint32_t, 0x00b2f494)[index], self->Value04};
    gp4::call_regs_stdcall(0x005b7bf0, c, args);
}
GP4_IMPL(0x005cb5b0, FUN_005cb5b0, "thiscall(ptr[0x100]:{4:u32, 8:u32[0..1], 0x18:i32[-2..8], 0x20:i32[-2..10], 0x24:ptr[0x40]:bytes}, ptr[0x40]:u8{=0,0x41,0x7f,0xff,0x20,0x61}, i32) -> void; globals=fuzz:i32; gfields={0x00b2f494*8/4:u32}")
