#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ac750 { const uint32_t* Vptr00; };
#pragma pack(pop)

typedef int32_t(__thiscall* Unknown_005ac750_Method)(void* self, void* event, uint32_t id, uint32_t arg);

// Calls virtual method 4 (vtable + 0x10) of the object with the event record, the record's word at +4
// (loaded into dx, so the upper half of the pushed dword is the incoming edx) and the second argument.
// The method returns its result unchanged.
// FUNCTION: GP4 0x005ac750
int32_t __fastcall FUN_005ac750(Unknown_005ac750* self, void* edx, void* event, uint32_t arg) {
    Unknown_005ac750_Method method = reinterpret_cast<Unknown_005ac750_Method>(const_cast<uint32_t*>(self->Vptr00)[4]);
    const uint32_t id = (reinterpret_cast<uint32_t>(edx) & 0xffff0000u) | *reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(event) + 4);
    return method(self, event, id, arg);
}
GP4_IMPL(0x005ac750, FUN_005ac750, "thiscall(ptr[0x20]:{0:u32{=0x005f9c4c}}, ptr[0x20]:{4:u16}, i32) -> i32")
