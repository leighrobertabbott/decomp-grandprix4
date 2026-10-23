#include <gp4/gp4.h>
#include <gp4/flags.h>

// Loads the "gconfig.txt" file record: points the current-record pointer [0x00826d11] at the record whose
// name is "gconfig.txt" (0x00827283), selects the loader by the record's mode byte (+0x55, in al), reads
// the file with 0x00535d14 and, when that succeeds (CF clear), zero-terminates the loaded text at
// buffer(+0x38) + length(+0x40) and parses it with 0x00530967 (esi = buffer). One register block is
// threaded through the callees; the flags are those of the last callee or of the final `add`.
// FUNCTION: GP4 0x00530931
void __cdecl FUN_00530931(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    GP4_GLOBAL(uint32_t, 0x00826d11) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x00827283)));
    const uint32_t rec = GP4_GLOBAL(uint32_t, 0x00826d11);
    c.eax = rec;
    c.eax = (c.eax & 0xffffff00u) | GP4_FIELD(uint8_t, rec, 0x55);
    gp4::call_regs(0x00536823, c);
    gp4::call_regs(0x00535d14, c);
    if ((c.eflags & gp4::flags::CF) == 0u) {
        const uint32_t block = GP4_GLOBAL(uint32_t, 0x00826d11);
        const uint32_t base = GP4_FIELD(uint32_t, block, 0x38);
        const uint32_t length = GP4_FIELD(uint32_t, block, 0x40);
        const uint32_t end = base + length;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(base, length));
        GP4_FIELD(uint8_t, end, 0) = 0u;
        c.eax = end;
        c.esi = GP4_FIELD(uint32_t, block, 0x38);
        gp4::call_regs(0x00530967, c);
    }
    *r = c;
}
GP4_IMPL(0x00530931, FUN_00530931, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=upper_00833d18+lower_00833e18+pool_005389b9+surfcopy_00549d55; gfields={0x008272bb:ptr[0x1100]:bytes, 0x008272c3:i32{=0,5,0x20,0x100}, 0x008272c7:i32{=0,5,0x20}, 0x008272cb:i32{=0x20,0x100,0x1000}, 0x008272d6:u8{=0,0xff}, 0x008272d7:u8{=0,0xff}, 0x008272d8:u8{=0,1,2,3,4,5,6,0xff}, 0x0081ea40:u32{=0,0,1}, 0x007aafd3:u8{=0,1,2}, 0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x008293ec:u32{=0xffffffff,0,1}, 0x008293f4:u32[0..0x3ff], 0x008293f8:u32[0..0x3ff]}")
