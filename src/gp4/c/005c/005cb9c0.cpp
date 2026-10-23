#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cb9c0 {
    uint8_t Unknown00[4];
    uint32_t Value04;
    int32_t Index08;
    uint8_t Unknown0c[0x10];
    int32_t Min1c;
    int32_t Max20;
    int32_t Value24;
};
#pragma pack(pop)

// Sets the clamped value at +0x24 (between +0x1c and +0x20) and, when it changed or `force` is set,
// queues a type-9 record through FUN_005b7bf0.
// FUNCTION: GP4 0x005cb9c0
void __fastcall FUN_005cb9c0(Unknown_005cb9c0* self, void* /*edx*/, int32_t value, uint32_t /*unused*/, char force) {
    int32_t* slot = &self->Value24;
    if (*slot != value || force != 0) {
        *slot = value;
        if (value > self->Max20) {
            *slot = self->Max20;
        }
        if (*slot < self->Min1c) {
            *slot = self->Min1c;
        }
        int32_t index = self->Index08;
        uint32_t table = GP4_ARRAY(uint32_t, 0x00b2f494)[index];
        gp4::thiscall_<0x005b7bf0, uint32_t>(reinterpret_cast<void*>(0x00b2ea18), 9u, (uint32_t)index,
                                              (uint32_t)(uintptr_t)slot, table, self->Value04);
    }
}
GP4_IMPL(0x005cb9c0, FUN_005cb9c0, "thiscall(ptr[0x100]:{0x4:u32, 0x8:i32[0..7], 0x1c:i32[-8..8], 0x20:i32[-8..8], 0x24:i32[-8..8]}, i32[-8..8], u32, u8{0,1,0x80}) -> void; gfields={0x00b2f494*8/4:u32}")
