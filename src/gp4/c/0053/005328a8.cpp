#include <gp4/gp4.h>
#include <gp4/flags.h>

#pragma pack(push, 1)
struct Unknown_827f8b {
    uint32_t Unknown00;
    uint32_t Unknown04;
};
#pragma pack(pop)

// Advances the counter of the record at 0x00827f8b (first dword + 1, clamped to the second dword,
// unsigned), then runs 0x0054fdde and 0x005ae990. When the link byte [0x007aafd3] is 0xff and the word
// [0x007a9476] is zero it also runs 0x0054ac83 and 0x0054a2c3 and sets the word to 8. Registers and
// flags thread through the callees.
// FUNCTION: GP4 0x005328a8
void __cdecl FUN_005328a8(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    Unknown_827f8b* rec = &GP4_GLOBAL(Unknown_827f8b, 0x00827f8b);
    c.esi = 0x00827f8bu;
    uint32_t value = rec->Unknown00 + 1u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(value, rec->Unknown04));
    if (!(value <= rec->Unknown04)) {
        value = rec->Unknown04;
    }
    rec->Unknown00 = value;
    c.eax = value;
    gp4::call_regs(0x0054fdde, c);
    gp4::call_regs(0x005ae990, c);

    const uint8_t link = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(link, 0xffu));
    if (link == 0xffu) {
        const uint16_t pending = GP4_GLOBAL(uint16_t, 0x007a9476);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(pending, 0u));
        if (pending == 0u) {
            gp4::call_regs(0x0054ac83, c);
            gp4::call_regs(0x0054a2c3, c);
            GP4_GLOBAL(uint16_t, 0x007a9476) = 8u;
        }
    }
    *r = c;
}
GP4_IMPL(0x005328a8, FUN_005328a8, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+list_00549db9+pool_00549db9; gfields={0x0083e69e:nptr[16]:layout=box_0054fe11, 0x00827f8b:u32{=0,1,2,0xfffffffe,0xffffffff}, 0x00827f8f:u32{=0,1,2,3,0xffffffff}, 0x007aafd3:u8{=0,0xff}, 0x007a9476:u16{=0,0,1,8}, 0x00a562e9:u8{=0,1}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
