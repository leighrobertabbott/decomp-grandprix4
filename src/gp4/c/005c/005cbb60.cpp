#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cbb60 {
    const uint32_t* Vptr00;
    uint8_t Unknown04[0x14];
    uint32_t Value18;
    uint32_t Value1c;
    int32_t Last20;
    uint8_t Unknown24[4];
    uint32_t* Entries28;
    uint8_t Unknown2c[8];
};
#pragma pack(pop)

typedef void(__fastcall* Unknown_005cbb60_Slot18)(Unknown_005cbb60* self, void* /*edx*/, int32_t a, int32_t b, int32_t c);

// Releases the objects of a type-4 widget: for every non-zero entry of the table at +0x28 (indices
// 0 .. Last20 inclusive) calls the slot release 0x005b8cf0 on the object at 0x00b36ac0, then frees the
// table, clears +0x18/+0x1c/+0x20 and calls the virtual method at vtable +0x18 with (0, 1, 0).
// FUNCTION: GP4 0x005cbb60
void __fastcall FUN_005cbb60(Unknown_005cbb60* self, void* /*edx*/) {
    if (self->Entries28 != nullptr) {
        int32_t i = 0;
        if (self->Last20 >= 0) {
            do {
                uint32_t entry = self->Entries28[i];
                if (entry != 0) {
                    gp4::thiscall_<0x005b8cf0, void>(reinterpret_cast<void*>(0x00b36ac0), entry);
                }
                i++;
            } while (i <= self->Last20);
        }
    }
    if (self->Entries28 != nullptr) {
        gp4::cdecl_<0x00446a60, int>(self->Entries28);
        self->Entries28 = nullptr;
    }
    self->Value18 = 0;
    self->Value1c = 0;
    self->Last20 = 0;
    reinterpret_cast<Unknown_005cbb60_Slot18>(self->Vptr00[0x18 / 4])(self, nullptr, 0, 1, 0);
}
GP4_IMPL(0x005cbb60, FUN_005cbb60, "thiscall(ptr[0x40]:{0:u32{=0x005fa5b8}, 0x20:i32[-1..4], 0x28:nptr[0x20]:u32{=0,1,2,3,4,5,6,7}}) -> void; gfields={0x00b36b0c*8/4:nptr[0x10]:{0:u32{=0,0x12345678}}, 0x00b3ab10:i32[0..40]}")
