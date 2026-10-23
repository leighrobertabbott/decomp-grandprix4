#include <gp4/gp4.h>
#include <gp4/flags.h>

// Builds the text of a menu page and runs it. The scripts are expanded one after the other into the buffer at
// 0x00823200 (0x0054d798 takes a text id in esi and keeps the cursor edi): 0x2c7, 0x2c2 + [0x007ad89e], 0x2c8,
// 0x2c9 + [0x007ad8a0], 0x2cc, then the number [0x007ad8a2] in digits (0x0054dac1), 0x2cd, the string 0x008222f8
// (0x0054d7c0), 0xb90 + ([0x007a943c] & 0x3f) and the string 0x008222f3. When [0x007ad89e] is 4 and [0x007ad8a2] is
// 100 the single text 0x2bb follows; otherwise 0x2bc, 0x2c2 + [0x007ad89e], 0x2bd, then (for a value other than 4)
// 0x2be, 0x2c3 + [0x007ad89e], 0x2bf (for 4: 0x2c0) and 0x2c1. The screen runner 0x0053c8af is started with
// esi = 0x0084c02e. Registers and flags are what it leaves.
static __declspec(noinline) void Script(gp4::Regs& c, uint32_t id) {
    c.esi = id;
    gp4::call_regs(0x0054d798, c);
}

// FUNCTION: GP4 0x0052ab5a
void __cdecl FUN_0052ab5a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = 0x327u;
    gp4::call_regs(0x00527f80, c);
    c.edi = 0x00823200u;
    Script(c, 0x2c7u);
    Script(c, GP4_GLOBAL(uint16_t, 0x007ad89e) + 0x2c2u);
    Script(c, 0x2c8u);
    Script(c, GP4_GLOBAL(uint16_t, 0x007ad8a0) + 0x2c9u);
    Script(c, 0x2ccu);
    c.eax = GP4_GLOBAL(uint16_t, 0x007ad8a2);
    gp4::call_regs(0x0054dac1, c);
    Script(c, 0x2cdu);
    c.esi = 0x008222f8u;
    gp4::call_regs(0x0054d7c0, c);
    Script(c, (GP4_GLOBAL(uint8_t, 0x007a943c) & 0x3fu) + 0xb90u);
    c.esi = 0x008222f3u;
    gp4::call_regs(0x0054d7c0, c);

    const uint32_t level = GP4_GLOBAL(uint16_t, 0x007ad89e);
    if (level == 4u && GP4_GLOBAL(uint16_t, 0x007ad8a2) == 0x64u) {
        Script(c, 0x2bbu);
    } else {
        Script(c, 0x2bcu);
        Script(c, GP4_GLOBAL(uint16_t, 0x007ad89e) + 0x2c2u);
        Script(c, 0x2bdu);
        if (GP4_GLOBAL(uint16_t, 0x007ad89e) == 4u) {
            Script(c, 0x2c0u);
        } else {
            Script(c, 0x2beu);
            Script(c, GP4_GLOBAL(uint16_t, 0x007ad89e) + 1u + 0x2c2u);
            Script(c, 0x2bfu);
        }
        Script(c, 0x2c1u);
    }
    c.esi = 0x0084c02eu;
    gp4::call_regs(0x0053c8af, c);
    *r = c;
}
GP4_IMPL(0x0052ab5a, FUN_0052ab5a, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=script_0054d798+case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x007ad89e:u16{=0,1,2,3,4,4,4}, 0x007ad8a0:u16{=0,1,2}, 0x007ad8a2:u16{=0,50,100,100}, 0x007a943c:u8{=0x16,0x1b,0x2b,0x56,0xd6}, 0x00836332*19/4:ptr[0x40]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}}; emu=skip:win32 PeekMessageA")
