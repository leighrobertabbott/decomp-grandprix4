#include <gp4/gp4.h>
#include <gp4/flags.h>

// Walks the 0x28-byte descriptor table at 0x00829840 up to the record whose first dword is -1. For a
// record with flag bit 0x80 set and bit 0x40 clear (flag byte at +0xd) the original reads its [+0x10]
// bytes at [+0x14] with `rep lodsb`; the loaded bytes and the esi/ecx/eax they change are discarded
// (pushal/popal restores every register), so the read has no visible effect. The flags that remain
// are those of the final `cmp dword [edx], -1` (equal).
// FUNCTION: GP4 0x00537da3
void __cdecl FUN_00537da3(gp4::Regs* r) {
    uint8_t* record = GP4_ARRAY(uint8_t, 0x00829840);
    uint32_t id = GP4_FIELD(uint32_t, record, 0);
    while (id != 0xffffffffu) {
        record += 0x28;
        id = GP4_FIELD(uint32_t, record, 0);
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(id, 0xffffffffu));
}
GP4_IMPL(0x00537da3, FUN_00537da3, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x00829840*3/0x28:u32{=0,1,0xffffffff}, 0x008298b8:u32{=0xffffffff}, 0x0082984d*3/0x28:u8{=0,0x40,0x80,0xc0,0xff}, 0x00829850*3/0x28:u32{=0,1,2,5}, 0x00829854*3/0x28:ptr[0x40]:bytes}")
