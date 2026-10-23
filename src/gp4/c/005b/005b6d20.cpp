#include <gp4/gp4.h>
#include <gp4/flags.h>

#pragma pack(push, 1)
struct Unknown_005b6d20_Object { uint8_t Unknown00[0x30]; int32_t State30; uint8_t Unknown34[0x371]; uint8_t Flag3a5; };
#pragma pack(pop)

// NO MATCH v1: a caller (FUN_005b4650 returns straight after the call) reads eax, which the original
// leaves untouched when the object is not in state 0xf. Target: regs routine with the stack argument.
//
// When the object with the given index in the pointer table at 0x00b3d52c is in state 0xf, calls
// FUN_005c9c20 on it (ecx = object) and sets its flag byte at +0x3a5. eax is the object then, otherwise
// the caller's eax; ecx is the object (or what the callee leaves).
// FUNCTION: GP4 0x005b6d20
void __cdecl FUN_005b6d20(gp4::Regs* r, int32_t arg0) {
    Unknown_005b6d20_Object* object = GP4_ARRAY(Unknown_005b6d20_Object*, 0x00b3d52c)[arg0];
    r->ecx = (uint32_t)(uintptr_t)object;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32((uint32_t)object->State30, 0xf));
    if (object->State30 == 0xf) {
        gp4::Regs c = *r;
        gp4::call_regs(0x005c9c20, c);
        r->ecx = c.ecx;
        r->edx = c.edx;
        r->eflags = c.eflags;
        Unknown_005b6d20_Object* again = GP4_ARRAY(Unknown_005b6d20_Object*, 0x00b3d52c)[arg0];
        r->eax = (uint32_t)(uintptr_t)again;
        again->Flag3a5 = 1;
    }
}
GP4_IMPL(0x005b6d20, FUN_005b6d20, "regs(eax:u32, arg0:i32{=0,1,2,3}) -> (eax); pop=4; gfields={0x00b3d52c*4/4:ptr[0x400]:{0x30:i32{=0xf,0,1}, 0x3c4:i32{=0}}}")
