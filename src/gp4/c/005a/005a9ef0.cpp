#include <gp4/gp4.h>

struct Unknown_005a9ef0_Sink;
typedef int32_t(__fastcall* Unknown_005a9ef0_Slot18)(Unknown_005a9ef0_Sink* self, void* edx, int32_t value);

#pragma pack(push, 1)
struct Unknown_005a9ef0_Sink { const uint32_t* Vptr00; };
struct Unknown_005a9ef0_List { uint8_t Unknown00[4]; uint16_t Count04; };
struct Unknown_005a9ef0_Entry { uint8_t Unknown00[0x84]; uint8_t Flag84; };
struct Unknown_005a9ef0 { uint8_t Unknown00[0xc]; Unknown_005a9ef0_Sink* Sink0c; };
#pragma pack(pop)

// Walks the first Count04 entries of `list` (looked up through 0x005b1b70); for each entry whose byte flag at
// +0x84 is 1 and whose value (0x005ab1f0) is nonzero, passes that value to the sink object's virtual method at
// vtable +0x18. Returns 4 when there is no sink or no list, else 0.
// FUNCTION: GP4 0x005a9ef0
int32_t __fastcall FUN_005a9ef0(Unknown_005a9ef0* self, void* /*edx*/, Unknown_005a9ef0_List* list) {
    if (self->Sink0c == nullptr) {
        return 4;
    }
    if (list == nullptr) {
        return 4;
    }
    for (uint32_t i = 0; static_cast<uint16_t>(i) < list->Count04; ++i) {
        Unknown_005a9ef0_Entry* entry = gp4::thiscall_<0x005b1b70, Unknown_005a9ef0_Entry*>(list, i);
        if (entry != nullptr && entry->Flag84 == 1) {
            int32_t value = gp4::thiscall_<0x005ab1f0, int32_t>(entry);
            if (value != 0) {
                Unknown_005a9ef0_Sink* sink = self->Sink0c;
                Unknown_005a9ef0_Slot18 method = reinterpret_cast<Unknown_005a9ef0_Slot18>(sink->Vptr00[6]);
                method(sink, const_cast<uint32_t*>(sink->Vptr00), value);
            }
        }
    }
    return 0;
}
GP4_IMPL(0x005a9ef0, FUN_005a9ef0, "thiscall(ptr[0x20]:{0xc:nptr[0x78]:{0:ptr[0x40]:{0x18:u32{=0x005a9d70}}}}, nptr[0x20]:{4:u16[0..4], 8:ptr[0x20]:{0:u32{=0x005f9a10}, 6:u16[0..3], 8:ptr[0x10]:{0*4/4:nptr[0xb0]:{0x54:u16{=0,1}, 0x56:u8{=0,1}, 0x84:u8{=0,1,1}, 0xac:u32{=0,1,0x55,0x1234}}}, 0xc:ptr[8]:bytes}}) -> i32")
