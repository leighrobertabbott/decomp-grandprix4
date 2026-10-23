#include <gp4/gp4.h>

struct Unknown_005a8620_Inner;
typedef int32_t(__thiscall* Unknown_005a8620_Method14)(Unknown_005a8620_Inner* inner, int32_t param);

#pragma pack(push, 1)
struct Unknown_005a8620_Inner { const uint32_t* Vptr00; };
struct Unknown_005a8620 { uint8_t Unknown00[0xc]; Unknown_005a8620_Inner* Inner0c; };
#pragma pack(pop)

// Forwards `param` to virtual method +0x14 of the object at +0xc, stores its result through `out` and
// returns whether it was 0; with no inner object returns 1 and stores nothing.
// FUNCTION: GP4 0x005a8620
int32_t __fastcall FUN_005a8620(Unknown_005a8620* self, void* /*edx*/, int32_t* out, int32_t param) {
    Unknown_005a8620_Inner* inner = self->Inner0c;
    if (inner == nullptr) {
        return 1;
    }
    Unknown_005a8620_Method14 method = reinterpret_cast<Unknown_005a8620_Method14>(const_cast<uint32_t*>(inner->Vptr00)[0x14 / 4]);
    int32_t result = method(inner, param);
    *out = result;
    return result == 0;
}
GP4_IMPL(0x005a8620, FUN_005a8620, "thiscall(ptr[0x20]:{0xc:nptr[0x80]:{0:ptr[0x100]:{0x14:u32{=0x005aaea0}}, 0x5c:u8{=0}}}, ptr[8]:bytes, i32{=0x10,8,1,0x108}) -> i32")
