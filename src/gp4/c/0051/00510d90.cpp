#include <gp4/gp4.h>
#include <gp4/flags.h>

extern "C" void __cdecl __cpuid(int cpuInfo[4], int function_id);

// Start-up of the display/sound mode state: cpuid leaf 0 (ebx/ecx/edx = vendor id, eax = highest leaf), the byte
// [0x009e7db2] = 2, [0x00874f44] (mode) = 0, [0x00875278] = 0x100, mode descriptor 0x00525f6b, [0x00874f48] = 0,
// viewport 0x00526020, [0x00874ef4] = -1, and [0x0096a3ac] = 4 when the byte is still 2, else 0. eax keeps the
// cpuid bits above al; al, ebx, ecx and edx are what the routine leaves, the flags those of `cmp al, 2`.
// FUNCTION: GP4 0x00510d90
void __cdecl FUN_00510d90(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    int id[4];
    __cpuid(id, 0);
    c.eax = (static_cast<uint32_t>(id[0]) & 0xffffff00u) | 2u;
    c.ebx = static_cast<uint32_t>(id[1]);
    c.ecx = static_cast<uint32_t>(id[2]);
    c.edx = static_cast<uint32_t>(id[3]);

    GP4_GLOBAL(uint8_t, 0x009e7db2) = 2u;
    gp4::cdecl_<0x00510def, void>();
    GP4_GLOBAL(uint32_t, 0x00874f44) = 0u;
    GP4_GLOBAL(uint32_t, 0x00875278) = 0x100u;
    gp4::call_regs(0x00525f6b, c);
    GP4_GLOBAL(uint32_t, 0x00874f48) = 0u;
    gp4::call_regs(0x00526020, c);
    GP4_GLOBAL(uint32_t, 0x00874ef4) = 0xffffffffu;

    const uint8_t al = GP4_GLOBAL(uint8_t, 0x009e7db2);
    c.eax = (c.eax & 0xffffff00u) | al;
    c.edx = (al == 2u) ? 4u : 0u;
    GP4_GLOBAL(uint32_t, 0x0096a3ac) = c.edx;

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(al, 2u));
}
GP4_IMPL(0x00510d90, FUN_00510d90, "regs() -> (eax, ebx, ecx, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=mode_00874f0c+mode_00526020; gfields={0x00874f4c:ptr[0x40]:{*bytes, 0:u32[2..4096], 4:u32[2..300], 8:i32[2..65536], 0xc:i32[1..65536], 0x18:u32{=0xffffffff,0,1,0x100}}, 0x00874f50:u32{=0xffffffff,0,1}, 0x007ad869:u8{=0,1}, 0x007a8ea6:i32{=480,600,768,1200}, 0x007a8ea2:u32{=640,800,1024,1600}, 0x008751a8:i32{=-1,0,1,3,8}, 0x0095416a:u8{=0,1}, 0x00954224:i32{=-1,0,5,0x20}, 0x007ad844:u8{=0,0xff}}")
