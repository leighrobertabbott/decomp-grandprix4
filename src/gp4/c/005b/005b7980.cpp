#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bcd00 { uint8_t Unknown00[0x10]; int32_t Slots10[1]; };
struct Unknown_005b7980_Object { uint8_t Unknown00[4]; uint32_t Value04; };
#pragma pack(pop)

// Looks up the object with the given index in the table of the object DAT_00b471c4 (FUN_005bcd00) and
// returns the dword at +4 of it, or 0 when there is none (`ret 4`).
// FUNCTION: GP4 0x005b7980
uint32_t __stdcall FUN_005b7980(int32_t index) {
    const Unknown_005b7980_Object* object = reinterpret_cast<const Unknown_005b7980_Object*>(
        gp4::thiscall_<0x005bcd00, int32_t>(GP4_GLOBAL(Unknown_005bcd00*, 0x00b471c4), index));
    if (object != nullptr) {
        return object->Value04;
    }
    return 0;
}
GP4_IMPL(0x005b7980, FUN_005b7980, "stdcall(i32[0..7]) -> u32; globals=fuzz:i32; gfields={0x00b471c4:ptr[0x100]:{0x10*8/4:nptr[0x40]:bytes}}")
