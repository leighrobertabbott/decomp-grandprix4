#include <gp4/gp4.h>

struct Unknown_005ad990;
typedef void(__thiscall* Method_005ad990)(Unknown_005ad990*);

#pragma pack(push, 1)
struct Entry_005ad990 { uint8_t Unknown00[0x40]; };
struct Unknown_005ad990 {
    Method_005ad990* Vtable00;
    uint8_t Unknown04[0x14];
    Entry_005ad990** Entries18;
    uint8_t Unknown1c[0x25c - 0x1c];
    int32_t* Present25c;
};
#pragma pack(pop)

// Looks up entry (index & 0xffff): returns 0xbbf when the presence table at +0x25c has no non-zero dword
// for it, 1 when the entry pointer in the table at +0x18 is null; otherwise brackets the call
// 0x005b1e40(entry, value) with the virtual methods at vtable +0xc and +0x14 and returns 0.
// FUNCTION: GP4 0x005ad990
int32_t __fastcall FUN_005ad990(Unknown_005ad990* self, void* /*edx*/, uint32_t index, int32_t value) {
    uint32_t i = index & 0xffff;
    if (self->Present25c[i] == 0) {
        return 0xbbf;
    }
    if (self->Entries18[i] != 0) {
        self->Vtable00[3](self);
        gp4::thiscall_<0x005b1e40, uint16_t>(self->Entries18[i], value);
        self->Vtable00[5](self);
        return 0;
    }
    return 1;
}
GP4_IMPL(0x005ad990, FUN_005ad990, "thiscall(ptr[0x270]:{0:u32{=0x005f9c80}, 0x18:ptr[0x100]:{0*0x10/4:nptr[0x40]:bytes}, 0x25c:ptr[0x100]:{0*0x10/4:u32{=0,1}}}, u32{=0,1,2,3,0x10001,0x20002,0xffff0003}, i32) -> i32")
