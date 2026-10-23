#include <gp4/gp4.h>
#include <gp4/flags.h>

// Frame-cell hand-off keyed by the mode in edx (esi = the cell record). Mode 1 refreshes the item flags with
// 0x00528b14, clears bit 7 of the record byte +0x1f, loads the cell value with 0x00539944 and sets bit 7 again
// when it equals the dword at +0x26. Mode 2, when the byte [0x0081d22b] differs from the dword at +0x26,
// stores that dword back with 0x00539a13 and runs 0x00528b14, 0x00527f81, 0x0053cd0f and 0x00549d12. Modes 5
// and 6 clear [0x0082fd88]; any other mode does nothing. edx is returned as 0; the other registers and the flags
// are those of the last instruction executed on the path taken.
// FUNCTION: GP4 0x00528aad
void __cdecl FUN_00528aad(gp4::Regs* r) {
    const uint32_t mode = r->edx;
    gp4::Regs c = *r;

    if (mode == 1u) {
        gp4::call_regs(0x00528b14, c);
        GP4_FIELD(uint8_t, c.esi, 0x1f) &= 0x7fu;
        gp4::call_regs(0x00539944, c);
        const uint32_t cell = GP4_FIELD(uint32_t, c.esi, 0x26);
        uint32_t flags = gp4::flags::sub32(c.eax, cell);
        if (c.eax == cell) {
            const uint8_t bits = static_cast<uint8_t>(GP4_FIELD(uint8_t, c.esi, 0x1f) | 0x80u);
            GP4_FIELD(uint8_t, c.esi, 0x1f) = bits;
            flags = gp4::flags::logic8(bits);
        }
        c.eflags = gp4::flags::merge(c.eflags, flags);
    } else if (mode == 2u) {
        c.eax = GP4_GLOBAL(uint8_t, 0x0081d22b);
        const uint32_t cell = GP4_FIELD(uint32_t, c.esi, 0x26);
        c.eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(c.eax, cell));
        if (c.eax != cell) {
            c.eax = cell;
            gp4::call_regs(0x00539a13, c);
            gp4::call_regs(0x00528b14, c);
            gp4::call_regs(0x00527f81, c);
            gp4::call_regs(0x0053cd0f, c);
            gp4::call_regs(0x00549d12, c);
        }
    } else if (mode == 5u) {
        c.eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(mode, 5u));
        GP4_GLOBAL(uint32_t, 0x0082fd88) = 0;
    } else {
        c.eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(mode, 6u));
        if (mode == 6u) {
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0;
        }
    }

    c.edx = 0;
    *r = c;
}
GP4_IMPL(0x00528aad, FUN_00528aad, "regs(eax:u32, ebx:ptr[8]:u32{=0,1}, ecx:u32, edx:u32{0,1,2,5,6,7}, esi:ptr[0x40]:{0xd:u8{=0,1,2,3}, 0x1f:u8, 0x26:u32{=0,1}}, edi:ptr[8]:bytes, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=cnt_0081d22b+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x0081d22b:u8{=0,1}}; emu=skip:win32 PeekMessageA")
