#include <gp4/gp4.h>

// Multimedia timer callback (stdcall with the five timeSetEvent arguments, all ignored): runs the
// pushal/popal tick routine 0x0054e757, which touches no register of its caller.
// FUNCTION: GP4 0x0050a190
void __stdcall FUN_0050a190(int32_t /*timerId*/, int32_t /*msg*/, int32_t /*user*/, int32_t /*dw1*/, int32_t /*dw2*/) {
    gp4::Regs regs = {};
    gp4::call_regs(0x0054e757, regs);
}
GP4_IMPL(0x0050a190, FUN_0050a190, "stdcall(i32, i32, i32, i32, i32) -> void; gfields={0x00b1d3dc:nptr[0x17d8]:layout=owner_004cb890, 0x00b1d3e4:u32{=0,1}, 0x007a9478:u32{=0,1,2,3,4,7}, 0x007a947c:u32{=0,1,5}, 0x007a9470:u16{=0,1,5}, 0x007a9476:u16{=0,1,5}, 0x0083000c:u32{=0,1,5}, 0x007aafff:u8{=0,1,5}, 0x007ab003:u8{=0,1,5}, 0x00838e74:u32{=0,1,5}, 0x0081e5bc:u32{=0,1,0xffffffff}}")
