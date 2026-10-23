#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cb870 {
    uint8_t Unknown00[0x18];
    int32_t Count18;
    int32_t Length1c;
    uint8_t Unknown20[0x4];
    uint16_t* Buffer24;
};
#pragma pack(pop)

// Loads a zero-terminated wide-character string from the in-memory stream `handle`: the common header
// (0x005cadd0), a count at +0x18, a zeroed heap buffer of count * 2 + 2 bytes stored at +0x24, then one
// word at a time into that buffer, counting the words in +0x1c, until a zero word has been read.
// FUNCTION: GP4 0x005cb870
void __fastcall FUN_005cb870(Unknown_005cb870* self, void* /*edx*/, int32_t handle) {
    gp4::thiscall_<0x005cadd0, void>(self, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(&self->Count18, 4, 1, handle);
    uint32_t bytes = static_cast<uint32_t>(self->Count18 * 2 + 2);
    uint8_t* block = reinterpret_cast<uint8_t*>(gp4::cdecl_<0x00446a40, uint32_t>(bytes));
    self->Buffer24 = reinterpret_cast<uint16_t*>(block);
    bytes = static_cast<uint32_t>(self->Count18 * 2 + 2);
    for (uint32_t words = bytes >> 2; words != 0; words--) {
        *reinterpret_cast<uint32_t*>(block) = 0;
        block += 4;
    }
    for (uint32_t rest = bytes & 3u; rest != 0; rest--) {
        *block = 0;
        block++;
    }
    self->Length1c = 0;
    uint16_t* word = self->Buffer24 - 1;
    do {
        word++;
        self->Length1c = self->Length1c + 1;
        gp4::cdecl_<0x005c2890, uint32_t>(word, 2, 1, handle);
    } while (*word != 0);
}
GP4_IMPL(0x005cb870, FUN_005cb870,
         "thiscall(ptr[0x40]:{0x1c:u32{=0}}, i32[0..7]) -> void; gfields={0x00b2ec24:i32{=0x420}, 0x00b47670*32/4:ptr[0x100]:{4:u16[0..40], 8*8/2:u16{=0,0x41,0x42}}, 0x00b476b0*32/4:i32{=4,5,8,16,40}, 0x00b476d0*32/4:i32{=0}, 0x00b4771b*8/1:u8{=0,0,1}}")
