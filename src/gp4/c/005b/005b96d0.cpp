#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b96d0_Entry { uint8_t Unknown00[0x88]; Unknown_005b96d0_Entry* Next88; };
struct Unknown_005b96d0_Font { uint8_t Unknown00[0x21514]; Unknown_005b96d0_Font* Next21514; };
struct Unknown_005b96d0 {
    Unknown_005b96d0_Font* Fonts00;
    uint32_t Unknown04;
    Unknown_005b96d0_Entry* Entries08;
};
#pragma pack(pop)

// Empties two owned singly linked lists: the entries headed at +8 (link at node+0x88; each is
// emptied with 0x005b9cc0 and freed with 0x00446a60) and then the font nodes headed at +0
// (link at node+0x21514; each is released with 0x005cc2e0 and freed with 0x00446a60); clears
// the heads at +0 and +4.
// FUNCTION: GP4 0x005b96d0
void __fastcall FUN_005b96d0(Unknown_005b96d0* self, void* /*edx*/) {
    Unknown_005b96d0_Entry* entry;
    while ((entry = self->Entries08) != nullptr) {
        self->Entries08 = entry->Next88;
        gp4::thiscall_<0x005b9cc0, void>(entry);
        gp4::cdecl_<0x00446a60, int>(entry);
    }
    Unknown_005b96d0_Font* font;
    while ((font = self->Fonts00) != nullptr) {
        self->Fonts00 = font->Next21514;
        gp4::thiscall_<0x005cc2e0, void>(font);
        gp4::cdecl_<0x00446a60, int>(font);
    }
    self->Fonts00 = nullptr;
    self->Unknown04 = 0;
}
GP4_IMPL(0x005b96d0, FUN_005b96d0, "thiscall(ptr[0x10]:{0:nptr[0x21518]:{0x2148c:nptr[16]:com=IDirect3DTexture8, 0x21514:nptr[0x21518]:{0x2148c:nptr[16]:com=IDirect3DTexture8, 0x21514:u32{=0}}}, 4:u32, 8:nptr[0x90]:{0x84:nptr[0x10]:{4:u32{=0}}, 0x88:nptr[0x90]:{0x84:nptr[0x10]:{4:u32{=0}}, 0x88:u32{=0}}}}) -> void; globals=layout=d3ddev_00b2e808")
