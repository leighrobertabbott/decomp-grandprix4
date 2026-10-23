#include <gp4/gp4.h>
#include <gp4/flags.h>

// Flags of `shr r32, 1` (oracle model): CF = the bit shifted out, OF = the old sign bit, AF = 0, ZF/PF from
// the result, SF = 0.
static inline uint32_t shr1Flags(uint32_t value) {
    const uint32_t result = value >> 1;
    return gp4::flags::logic32(result) | (value & 1u ? gp4::flags::CF : 0u) | (value >> 31 ? gp4::flags::OF : 0u);
}

// Menu item value text (esi = the item record: words +4/+6/+8/+0xa are the rectangle, +0xd the value width,
// +0xe the pointer to the value cell). The text colour is set (0x0054cc96, 0x1f1f; 0x0054cb4a with al = 1),
// the item rectangle is queued (0x00549db9) and the text cursor placed in the middle of it (0x0054cb7e:
// x = (+4 + +8) / 2). The cell value (0x00539944, width from +0xd) selects the 0xc-byte entry
// 0x007c3ae4 + 0xc * value, remembered in [0x00823698]; the text of ids 0xa7c + value (with the number of
// 0x0054dab4) and 0xac0 + value is expanded at 0x00823100, followed by "(" + the entry's word +4 as text
// (0x0053afa7) + ")". The result is drawn (0x0054d707, 0x0054d211) and the colours are restored (al = 0,
// 0x7fff). One register block is threaded through every call; the push/pop pairs keep the cell
// position (ebx) and the value (esi) across calls.
// FUNCTION: GP4 0x0053ba4d
void __cdecl FUN_0053ba4d(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = 0x1f1fu;
    gp4::call_regs(0x0054cc96, c);
    c.eax = (c.eax & 0xffffff00u) | 1u;
    gp4::call_regs(0x0054cb4a, c);

    c.ebx = GP4_FIELD(uint16_t, c.esi, 4);
    c.eax = GP4_FIELD(uint16_t, c.esi, 6);
    c.ebp = GP4_FIELD(uint16_t, c.esi, 8);
    c.ecx = GP4_FIELD(uint16_t, c.esi, 0xa);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x0054a1d7, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, 1u));
    c.eax += 1u;
    gp4::call_regs(0x0054cb7e, c);

    const uint32_t sum = c.ebx + c.ebp;
    c.eflags = gp4::flags::merge(c.eflags, shr1Flags(sum));
    c.ebx = sum >> 1;
    const uint32_t savedX = c.ebx;
    c.ebx = GP4_FIELD(uint32_t, c.esi, 0xe);
    gp4::call_regs(0x00539944, c);

    const uint32_t value = c.eax;
    GP4_GLOBAL(uint32_t, 0x00823698) = value * 0xcu + 0x007c3ae4u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(value * 0xcu, 0x007c3ae4u));

    c.edi = 0x00823100u;
    c.esi = value;
    const uint32_t savedValue = c.esi;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.esi, 0xa7cu));
    c.esi += 0xa7cu;
    gp4::call_regs(0x0054d798, c);
    gp4::call_regs(0x0054dab4, c);
    c.esi = savedValue;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.esi, 0xac0u));
    c.esi += 0xac0u;
    gp4::call_regs(0x0054d798, c);
    gp4::call_regs(0x0054da9d, c);

    c.eax = (c.eax & 0xffffff00u) | 0x28u;
    GP4_FIELD(uint8_t, c.edi, 0) = 0x28u;
    c.edi += 1u;
    c.esi = GP4_GLOBAL(uint32_t, 0x00823698);
    c.eax = GP4_FIELD(uint16_t, c.esi, 4);
    gp4::call_regs(0x0053afa7, c);
    c.eax = (c.eax & 0xffffff00u) | 0x29u;
    GP4_FIELD(uint8_t, c.edi, 0) = 0x29u;
    c.edi += 1u;
    GP4_FIELD(uint8_t, c.edi, 0) = 0u;

    c.esi = 0x00823100u;
    c.ebx = savedX;
    gp4::call_regs(0x0054d707, c);
    gp4::call_regs(0x0054d211, c);
    c.eax = (c.eax & 0xffffff00u) | 0u;
    gp4::call_regs(0x0054cb4a, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    *r = c;
}
GP4_IMPL(0x0053ba4d, FUN_0053ba4d, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16,0xd:u8,0xe:ptr[8]:{0:u32{=0,1,2,3,4,5}}}, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+script_all_00835846+list_00549db9+pool_00549db9+textout_0054d211+items_0054d7c0+script_0053afa7+script_0054dab4; gfields={0x007ad8ac:u16{=0,1,0xffff}}")
