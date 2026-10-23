#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a78d0 { uint32_t Unknown00; void* Manager04; };
#pragma pack(pop)

// Looks the entry `index` up in the manager at +4 (0x005b1b70) and runs 0x005ab390 on it, with the edx that the
// lookup leaves behind. Returns 0x1b59 when there is no manager and 7000 when the entry does not exist
// (`ret 4`).
// FUNCTION: GP4 0x005a78d0
int32_t __fastcall FUN_005a78d0(Unknown_005a78d0* self, void* /*edx*/, uint32_t index) {
    if (self->Manager04 == nullptr) {
        return 0x1b59;
    }
    gp4::Regs lookup = {};
    lookup.ecx = (uint32_t)self->Manager04;
    const uint32_t args[1] = {index};
    gp4::call_regs_stdcall(0x005b1b70, lookup, args);
    if (lookup.eax == 0) {
        return 7000;
    }
    gp4::Regs sound = {};
    sound.ecx = lookup.eax;
    sound.edx = lookup.edx;
    gp4::call_regs(0x005ab390, sound);
    return (int32_t)sound.eax;
}
GP4_IMPL(0x005a78d0, FUN_005a78d0, "thiscall(ptr[0x10]:{4:nptr[0x20]:{8:ptr[0x20]:{0:u32{=0x005f9a10}, 6:u16[0..3], 8:ptr[0x10]:{0*4/4:nptr[0xb0]:{0x1c:ptr[0x230]:{0:ptr[0x100]:{0x24:u32{=0x005a8310}}}, 0x3a:u8, 0x54:i16{=-1,0,1,2,0x7f,0x80,-2}, 0x57:u8{=0,1}}}, 0xc:ptr[8]:bytes}}}, u32{=0,1,2,3,4,0x10001,0xffff0003}) -> i32")
