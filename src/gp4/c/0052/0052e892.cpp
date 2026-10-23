#include <gp4/gp4.h>
#include <gp4/flags.h>

// Validates the file-name text at 0x0082471a. Returns with CF set after showing an error screen
// (0x0053c8c8) and CF clear when the name is acceptable. A reserved device name (0x0052f578) shows
// the screen record 0x00826daa; a base name (up to the first '.' or the terminator) longer than 44
// characters shows 0x00826d5a; when al is '.' on entry a second '.' shows 0x00826d6e and an extension
// longer than 3 characters 0x00826d82. Otherwise each character is checked against the allowed byte
// ranges (0x0052e959); at the first rejected character the text of script 0x256 is expanded into the
// buffer at edi (0x0054d78d) and the name is appended to it with the offending character wrapped in
// 01 04 <c> 01 18, then the record 0x00826d96 is shown. Registers and flags thread through the callees.
// FUNCTION: GP4 0x0052e892
static void showRecord(gp4::Regs& c, uint32_t record, uint32_t arith) {
    c.esi = record;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    gp4::call_regs(0x0053c8c8, c);
    c.eflags |= gp4::flags::CF;
}

void __cdecl FUN_0052e892(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0052f578, c);
    if (c.eflags & gp4::flags::CF) {
        c.esi = 0x00826daau;
        gp4::call_regs(0x0053c8c8, c);
        c.eflags |= gp4::flags::CF;
        *r = c;
        return;
    }

    uint32_t ebx = 0x0082471au;
    for (;;) {
        const uint8_t b = GP4_FIELD(uint8_t, ebx, 0);
        if (b == 0u || b == 0x2eu) {
            break;
        }
        ++ebx;
    }
    uint32_t ecx = ebx - 0x0082471au;
    c.ebx = ebx;
    c.ecx = ecx;
    if (ecx > 0x2cu) {
        showRecord(c, 0x00826d5au, gp4::flags::sub32(ecx, 0x2cu));
        *r = c;
        return;
    }

    uint32_t al = c.eax & 0xffu;
    if (al == 0x2eu) {
        ecx = ebx;
        uint32_t arith;
        for (;;) {
            al = GP4_FIELD(uint8_t, ebx, 0);
            ++ebx;
            arith = gp4::flags::sub8(al, 0x2eu);
            c.eax = (c.eax & 0xffffff00u) | al;
            c.ebx = ebx;
            c.ecx = ecx;
            if (al == 0x2eu) {
                showRecord(c, 0x00826d6eu, arith);
                *r = c;
                return;
            }
            arith = gp4::flags::logic8(al);
            if (al == 0u) {
                break;
            }
        }
        ebx -= ecx;
        c.ebx = ebx;
        if (ebx > 4u) {
            showRecord(c, 0x00826d82u, gp4::flags::sub32(ebx, 4u));
            *r = c;
            return;
        }
    }

    ebx = 0x0082471au;
    for (;;) {
        const uint8_t b = GP4_FIELD(uint8_t, ebx, 0);
        c.ebx = ebx;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(b, 0u));
        if (b == 0u) {
            break;
        }
        c.eax = (c.eax & 0xffffff00u) | b;
        gp4::call_regs(0x0052e959, c);
        if (c.eflags & gp4::flags::CF) {
            c.esi = 0x256u;
            gp4::call_regs(0x0054d78d, c);
            uint32_t src = 0x0082471au;
            uint32_t dst = c.edi;
            uint32_t ch;
            for (;;) {
                if (src == c.ebx) {
                    GP4_FIELD(uint8_t, dst, 0) = 1u;
                    GP4_FIELD(uint8_t, dst, 1) = 4u;
                    ch = GP4_FIELD(uint8_t, src, 0);
                    ++src;
                    GP4_FIELD(uint8_t, dst, 2) = static_cast<uint8_t>(ch);
                    GP4_FIELD(uint8_t, dst, 3) = 1u;
                    GP4_FIELD(uint8_t, dst, 4) = 0x18u;
                    dst += 5u;
                } else {
                    ch = GP4_FIELD(uint8_t, src, 0);
                    ++src;
                    GP4_FIELD(uint8_t, dst, 0) = static_cast<uint8_t>(ch);
                    ++dst;
                }
                c.eax = (c.eax & 0xffffff00u) | ch;
                if (ch == 0u) {
                    break;
                }
            }
            c.esi = src;
            c.edi = dst;
            showRecord(c, 0x00826d96u, gp4::flags::logic8(ch));
            *r = c;
            return;
        }
        ++ebx;
    }
    c.eflags &= ~static_cast<uint32_t>(gp4::flags::CF);
    *r = c;
}
GP4_IMPL(0x0052e892, FUN_0052e892, "regs(eax:u32{=0x2e,0x1234562e,0,0x41,0xffffff2e}, ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=lower_00833e18+case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x0082471a:u32{=0x316d6f63,0x314d4f43,0x2e6e6f63,0x006e7270,0x61616161,0x61616161,0x61616161,0x61616161,0x00000000,0x2e616161,0x61612e61,0x2a61612a}, 0x0082471e*7/1:u8{=0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x41,0x35,0x2e,0x00,0x2a,0x3f,0x20}, 0x00824725*34/1:u8{=0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x2e,0x00}, 0x00824747*16/1:u8{=0x61,0x61,0x61,0x61,0x61,0x61,0x61,0x41,0x35,0x2e,0x00,0x2a,0x3f,0x20}, 0x00a562e9:u8{=0,1}, 0x00826d5e:u32{=0xffffffff,0,1}, 0x00826d66*2/4:u32[0..0x3ff], 0x00826d72:u32{=0xffffffff,0,1}, 0x00826d7a*2/4:u32[0..0x3ff], 0x00826d86:u32{=0xffffffff,0,1}, 0x00826d8e*2/4:u32[0..0x3ff], 0x00826d9a:u32{=0xffffffff,0,1}, 0x00826da2*2/4:u32[0..0x3ff], 0x00826dae:u32{=0xffffffff,0,1}, 0x00826db6*2/4:u32[0..0x3ff], 0x00835846*0x410/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
