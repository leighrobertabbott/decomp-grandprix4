#include <gp4/gp4.h>
#include <gp4/flags.h>

// Merges the changed bits of the two menu words: edx = [0x00827fd8] ^ [0x00827fdc], ebx = [0x00827fd8] & edx and
// the word [0x007ad892] becomes ((word | edx) ^ edx) | ebx, i.e. the bits where the two dwords differ take the value
// they have in [0x00827fd8]. Then 0x0054ad3c closes the wait. eax holds the merged (32-bit) value; the flags
// entering the callee are those of the final `or`.
// FUNCTION: GP4 0x00532f96
void __cdecl FUN_00532f96(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    const uint32_t current = GP4_GLOBAL(uint32_t, 0x00827fd8);
    const uint32_t changed = current ^ GP4_GLOBAL(uint32_t, 0x00827fdc);
    const uint32_t kept = GP4_GLOBAL(uint32_t, 0x00827fd8) & changed;
    uint32_t value = GP4_GLOBAL(uint16_t, 0x007ad892);
    value = value | changed;
    value = value ^ changed;
    value = value | kept;
    GP4_GLOBAL(uint16_t, 0x007ad892) = static_cast<uint16_t>(value);
    c.edx = changed;
    c.ebx = kept;
    c.eax = value;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(value));
    gp4::call_regs(0x0054ad3c, c);
    *r = c;
}
GP4_IMPL(0x00532f96, FUN_00532f96, "regs(ecx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3; gfields={0x007aafd3:u8{=0,0xff,0xff,0xff}, 0x007aafda:u8{=0,1,1,2}}; emu=skip:win32 PeekMessageA")
