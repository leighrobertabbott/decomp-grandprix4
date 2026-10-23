#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab0e0 { uint8_t Unknown00[0x14]; void* Target14; uint8_t Unknown18[0xe8]; };
struct Unknown_005ab0e0_Record { uint8_t Unknown00[0x100]; };
#pragma pack(pop)

// Asks the object at +0x14 for its slot 4 (virtual call through 0x005ac770). When the slot is empty returns 4;
// otherwise passes the low byte of the argument, converted to float, to the event record initialiser 0x005ab5e0
// on the record that slot holds.
// FUNCTION: GP4 0x005ab0e0
int32_t __fastcall FUN_005ab0e0(Unknown_005ab0e0* self, void* /*edx*/, uint32_t value) {
    Unknown_005ab0e0_Record* record;
    gp4::thiscall_<0x005ac770, int32_t>(self->Target14, 4u, reinterpret_cast<uint32_t*>(&record));
    if (record == nullptr) {
        return 4;
    }
    return gp4::thiscall_<0x005ab5e0, int32_t>(record, static_cast<float>(static_cast<int32_t>(value & 0xff)));
}
GP4_IMPL(0x005ab0e0, FUN_005ab0e0, "thiscall(ptr[0x100]:{0x14:ptr[0x20]:{0:u32{=0x005f9c4c}, 6:u16[0..8], 8:ptr[0x40]:{0x10:nptr[0x100]:bytes}, 0xc:ptr[0x20]:bytes}}, i32) -> i32")
