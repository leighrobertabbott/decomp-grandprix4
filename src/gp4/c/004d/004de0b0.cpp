#include <gp4/gp4.h>

// Tail jump (`jmp 0x4deed0`): the two stack arguments (view, car) and ecx pass through untouched.
// FUNCTION: GP4 0x004de0b0
int32_t __fastcall FUN_004de0b0(void* self, void* /*edx*/, int32_t view, int32_t car) {
    return gp4::thiscall_<0x004deed0, int32_t>(self, view, car);
}
GP4_IMPL(0x004de0b0, FUN_004de0b0, "thiscall(ptr[0x100]:{0x7c:i32{=0}, 0x84:ptr[0x80]:bytes, 0x88:ptr[0x160]:{0*88/4:ptr[0x80]:bytes}, 0x8c:ptr[0x300]:f32, 0x90:ptr[0x300]:f32, 0x94:ptr[0xc0]:f32, 0x98:ptr[0xc0]:f32, 0x9c:f32[0..3]}, i32[0..3], i32[0..21]) -> i32; gfields={0x00aa1b54:u8{=0,1}, 0x00aa1b20:i32[0..4], 0x00a539bc:ptr[0x10]:{0:u8{=0,1}}, 0x00a539c0:ptr[0x70]:{0x48:ptr[0xdc0]:f32}, 0x00aa0820:ptr[0x30]:f32, 0x00aa1ae8:ptr[0x100]:f32, 0x00662380*48/4:f32, 0x00662440*44/4:f32}")
