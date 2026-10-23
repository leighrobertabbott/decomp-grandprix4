#include <gp4/gp4.h>
#include <gp4/flags.h>

// Writes the system.txt body at the cursor edi: the header line "; Grand Prix 4 System File - do not
// edit" (0x00833b1c), then one "name = value" line each for save_state_on_exit (signed byte
// [0x008339ac] looked up in the table 0x00833a2c), install_level (byte [0x008339ae], table
// 0x00833a44), minimum_allowable_version (dword [0x008339b0] as a number), language_name (the text
// buffer 0x008339b4), user_name (the text buffer 0x008339c8) and animation_quality (byte [0x008339af],
// table 0x00833a6c), a closing text (0x00833b13) and a NUL at the final cursor. The row writers
// 0x0054c70c / 0x0054c67d / 0x0054c6a0 / 0x0054c6c1 and the expander 0x0054d7c0 thread the registers.
// FUNCTION: GP4 0x0054c5f6
void __cdecl FUN_0054c5f6(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    c.esi = 0x00833b1cu;
    gp4::call_regs(0x0054d7c0, c);

    c.esi = 0x00833a86u;
    c.eax = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(GP4_GLOBAL(uint8_t, 0x008339ac))));
    c.ebx = 0x00833a2cu;
    gp4::call_regs(0x0054c70c, c);

    c.esi = 0x00833a99u;
    c.eax = GP4_GLOBAL(uint8_t, 0x008339ae);
    c.ebx = 0x00833a44u;
    gp4::call_regs(0x0054c70c, c);

    c.esi = 0x00833aa7u;
    c.eax = GP4_GLOBAL(uint32_t, 0x008339b0);
    gp4::call_regs(0x0054c67d, c);

    c.esi = 0x00833ac1u;
    c.eax = 0x008339b4u;
    gp4::call_regs(0x0054c6a0, c);

    c.esi = 0x00833acfu;
    c.eax = 0x008339c8u;
    gp4::call_regs(0x0054c6c1, c);

    c.esi = 0x00833ad9u;
    c.eax = GP4_GLOBAL(uint8_t, 0x008339af);
    c.ebx = 0x00833a6cu;
    gp4::call_regs(0x0054c70c, c);

    c.esi = 0x00833b13u;
    gp4::call_regs(0x0054d7c0, c);

    GP4_GLOBAL(uint8_t, c.edi) = 0u;
    *r = c;
}
GP4_IMPL(0x0054c5f6, FUN_0054c5f6, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:u32, edi:ptr[0x400]:bytes) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=items_0054d7c0; gfields={0x008339ac:u8{=0,1,2,3,4,0x80,0xff}, 0x008339ae:u8{=0,1,2,3,4,0xff}, 0x008339af:u8{=0,1,2,3,4,0xff}, 0x008339b0:u32{=0,1,5,9,10,99,100,12345,0xfffffffb,0xffffffff,0x7fffffff,0x80000000}, 0x008339b4*20/1:u8{=0,0x41,0x61,0x20,0x30,0x39}, 0x008339c8*31/1:u8{=0,0x41,0x61,0x20,0x30,0x39}}")
