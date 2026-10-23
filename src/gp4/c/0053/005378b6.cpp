#include <gp4/gp4.h>
#include <gp4/flags.h>

// Walks the 0x28-byte block descriptor table at 0x00829840 up to the record whose first dword is -1 and
// releases (0x00537918, edx = the record) every record that is in use (byte +0xd bit 7 set, bit 6 clear)
// and either has the flag 0x8000 in dword +8, or whose dword +0x10 differs from its dword +0, or whose
// flag dword's low three bits overlap [0x0082979c] and 0x00537dc9 reports a flag of the current level
// (eax = -1). pushal/popal restore every register, so only the flags remain: those of the final
// `cmp dword [edx], -1` (equal).
// FUNCTION: GP4 0x005378b6
void __cdecl FUN_005378b6(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.edx = 0x00829840u;
    for (;;) {
        const uint32_t id = GP4_FIELD(uint32_t, c.edx, 0);
        if (id == 0xffffffffu) {
            break;
        }
        const uint32_t state = GP4_FIELD(uint8_t, c.edx, 0xd);
        if ((state & 0x80u) != 0u && (state & 0x40u) == 0u) {
            const uint32_t flags = GP4_FIELD(uint32_t, c.edx, 8);
            bool release = true;
            if ((flags & 0x8000u) == 0u && GP4_FIELD(uint32_t, c.edx, 0x10) == id) {
                release = false;
                if ((GP4_GLOBAL(uint32_t, 0x0082979c) & (flags & 7u)) == 0u) {
                    gp4::call_regs(0x00537dc9, c);
                    release = (c.eax == 0xffffffffu);
                }
            }
            if (release) {
                gp4::call_regs(0x00537918, c);
            }
        }
        c.edx += 0x28u;
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(0xffffffffu, 0xffffffffu));
}
GP4_IMPL(0x005378b6, FUN_005378b6, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x00829840*3/0x28:u32{=0,1,2,0xffffffff}, 0x008298b8:u32{=0xffffffff}, 0x00829848*3/0x28:u32{=0,1,2,5,7,0x80,0x81,0xf0,0x8000,0x8001}, 0x0082984d*3/0x28:u8{=0,0x40,0x80,0xc0,0x80,0x80,0x80,0xff}, 0x00829850*3/0x28:u32{=0,1,2}, 0x00829854*3/0x28:u32{=0,0x1234,0x40000}, 0x0082979c:u32{=0,1,2,4,7}, 0x0081e5c4:u32{=0,0x20,0x21,0x30,0x31,0x40,0x41,0x100}, 0x00829778:u8{=0xff,0xff,0xff,0}, 0x00829777:u8{=0,1,2,2}, 0x00829779:u8{=0xff,0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}")
