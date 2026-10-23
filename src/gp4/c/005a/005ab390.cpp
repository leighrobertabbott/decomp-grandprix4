#include <gp4/gp4.h>

struct Unknown_005ab390_Owner;

typedef int32_t(__thiscall* Unknown_005ab390_Method)(Unknown_005ab390_Owner* owner, uint32_t first, uint32_t second);

#pragma pack(push, 1)
struct Unknown_005ab390_Owner { const uint32_t* Vptr00; };
struct Unknown_005ab390 {
    uint8_t Unknown00[0x1c];
    Unknown_005ab390_Owner* Owner1c;
    uint8_t Unknown20[0x1a];
    uint8_t Byte3a;
    uint8_t Unknown3b[0x19];
    int16_t Index54;
    uint8_t Unknown56;
    uint8_t Active57;
};
#pragma pack(pop)

// When the signed word +0x54 is not -1 and the byte +0x57 is 1, calls virtual method 9 (vtable +0x24) of the
// owner at +0x1c with the word and the byte +0x3a and returns its result; otherwise returns 1. The method
// receives the full registers the original pushes: edx with its low word replaced by the index, and `this`
// with its low byte replaced by the byte.
// FUNCTION: GP4 0x005ab390
int32_t __fastcall FUN_005ab390(Unknown_005ab390* self, void* edx) {
    int16_t index = self->Index54;
    if (index != -1 && self->Active57 == 1) {
        Unknown_005ab390_Owner* owner = self->Owner1c;
        const uint32_t first = (reinterpret_cast<uint32_t>(edx) & 0xffff0000u) | static_cast<uint16_t>(index);
        const uint32_t second = (reinterpret_cast<uint32_t>(self) & 0xffffff00u) | self->Byte3a;
        Unknown_005ab390_Method method = reinterpret_cast<Unknown_005ab390_Method>(const_cast<uint32_t*>(owner->Vptr00)[0x24 / 4]);
        return method(owner, first, second);
    }
    return 1;
}
GP4_IMPL(0x005ab390, FUN_005ab390, "thiscall(ptr[0x60]:{0x1c:ptr[0x230]:{0:ptr[0x100]:{0x24:u32{=0x005a8310}}}, 0x3a:u8, 0x54:i16{=-1,0,1,2,0x7f,0x80,-2}, 0x57:u8{=0,1}}) -> i32")
