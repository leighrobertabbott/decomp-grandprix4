#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b7bf0 {
    Unknown_005b7bf0* Next00;
    uint32_t Value04;
    uint32_t Value08;
    uint32_t Value0c;
    uint32_t Value10;
    uint32_t Value14;
};
#pragma pack(pop)

// FUNCTION: GP4 0x005b7bf0
Unknown_005b7bf0* __stdcall FUN_005b7bf0(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e) {
    auto* storage = gp4::cdecl_<0x00446a40, Unknown_005b7bf0*>(0x18);
    auto* record = storage ? gp4::thiscall_<0x005b7bb0, Unknown_005b7bf0*>(storage) : nullptr;
    record->Value04 = a;
    record->Value08 = b;
    record->Value0c = c;
    record->Value10 = d;
    record->Value14 = e;
    record->Next00 = GP4_GLOBAL(Unknown_005b7bf0*, 0x00b47670);
    GP4_GLOBAL(Unknown_005b7bf0*, 0x00b47670) = record;
    return record;
}
GP4_IMPL(0x005b7bf0, FUN_005b7bf0, "stdcall(u32, u32, u32, u32, u32) -> u32; globals=fuzz:i32")
