#include <gp4/gp4.h>
#include <gp4/flags.h>

// Rebuilds the slot-order tables of the driver list. [0x007c2e96] (word, n) is the number of rows kept at
// 0x007c3260 (22 bytes each). 0x005484a8 runs first. The 22 slot bytes at 0x007c31f2 are masked with 0x3f into
// 0x00831d67. The 22 slot bytes at 0x007c31dc (masked) go into row n - 1 of the table at 0x007c3260, replaced by 0
// when the dword at 0x007c3204 + slot * 4 is not above 0. Then for each of the 22 masked bytes at 0x00831d67 a
// byte per row is stored through the pointer [0x00831b61] (esi): 0xff for a slot of 0 or above 0x16, otherwise
// the index of the slot in that row (0..21), or the index | 0x80 when the row holds the slot | 0x80, or 0xff when
// it is not there. The last row is translated byte by byte with 0x00549976 into 0x00831d0d (6 bytes); 0x00831d13
// is filled with six 0xff and receives (up to six) the 0x00549976 positions of the slots of 0x007c31dc that are
// above -1000 in the dword table and for which 0x0054853f answers -1; [0x00831d64] is cleared, 0x005497e1 runs
// and the dwords at 0x00831b65 get i * 0x140 / n for i = 1..n (0 when n is 0). One register block is threaded through
// every call; the flags are those of the final `cmp cx, [0x007c2e96]`.
// FUNCTION: GP4 0x00549106
void __cdecl FUN_00549106(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x005484a8, c);

    // Slot copy: lodsb / and al, 0x3f / stosb, 22 times.
    for (uint32_t i = 0u; i < 0x16u; ++i) {
        const uint8_t slot = GP4_FIELD(uint8_t, 0x007c31f2u, i);
        GP4_FIELD(uint8_t, 0x00831d67u, i) = static_cast<uint8_t>(slot & 0x3fu);
        c.eax = (c.eax & ~0xffu) | (slot & 0x3fu);
    }
    c.esi = 0x007c31f2u + 0x16u;
    c.edi = 0x00831d67u + 0x16u;
    c.ecx = 0u;

    // The newest row of the table at 0x007c3260.
    const uint32_t rows = GP4_GLOBAL(uint16_t, 0x007c2e96);
    const uint32_t lastRow = (rows - 1u) * 0x16u + 0x007c3260u;
    c.edi = lastRow;
    c.esi = 0x007c31dcu;
    c.ecx = 0x16u;
    do {
        uint32_t slot = GP4_FIELD(uint8_t, c.esi, 0) & 0x3fu;
        c.esi += 1u;
        const int32_t weight = GP4_FIELD(int32_t, 0x007c3204u, slot * 4u);
        if (weight <= 0) {
            slot = 0u;
        }
        c.eax = slot;
        GP4_FIELD(uint8_t, c.edi, 0) = static_cast<uint8_t>(slot);
        c.edi += 1u;
        c.ecx -= 1u;
    } while (c.ecx != 0u);

    // For each wanted slot (22 of them) the position of the slot in every row.
    c.ebx = 0x16u;
    c.esi = GP4_GLOBAL(uint32_t, 0x00831b61);
    c.edi = 0x00831d67u;
    do {
        c.eax = (c.eax & ~0xffu) | (GP4_FIELD(uint8_t, c.edi, 0) & 0x3fu);
        GP4_GLOBAL(uint8_t, 0x00831b60) = static_cast<uint8_t>(c.eax);
        const uint32_t savedEbx = c.ebx;
        const uint32_t savedEdi = c.edi;
        c.edx = 0u;
        c.edi = 0x007c3260u;
        do {
            const uint32_t rowStart = c.edi;
            c.eax = (c.eax & ~0xffu) | GP4_GLOBAL(uint8_t, 0x00831b60);
            const uint32_t wanted = c.eax & 0xffu;
            if (wanted == 0u || wanted > 0x16u) {
                GP4_FIELD(uint8_t, c.esi, 0) = 0xffu;
            } else {
                c.ecx = 0x16u;
                const uint32_t marked = wanted | 0x80u;
                c.eax = (c.eax & ~0xff00u) | (marked << 8);
                for (;;) {
                    const uint32_t cell = GP4_FIELD(uint8_t, c.edi, 0);
                    if (wanted == cell) {
                        c.eax = 0x16u - c.ecx;
                        break;
                    }
                    if (marked == cell) {
                        c.eax = (0x16u - c.ecx) | 0x80u;
                        break;
                    }
                    c.edi += 1u;
                    c.ecx -= 1u;
                    if (c.ecx == 0u) {
                        c.eax = (c.eax & ~0xffu) | 0xffu;
                        break;
                    }
                }
                GP4_FIELD(uint8_t, c.esi, 0) = static_cast<uint8_t>(c.eax);
            }
            c.esi += 1u;
            c.edi = rowStart + 0x16u;
            c.edx += 1u;
        } while (static_cast<uint16_t>(c.edx) < GP4_GLOBAL(uint16_t, 0x007c2e96));
        c.edi = savedEdi + 1u;
        c.ebx = savedEbx - 1u;
    } while (c.ebx != 0u);

    // Positions of the six slots of the newest row.
    c.eax = lastRow;
    c.esi = lastRow;
    c.ebx = 0x00831d0du;
    c.ecx = 6u;
    do {
        c.eax = (c.eax & ~0xffu) | GP4_FIELD(uint8_t, c.esi, 0);
        c.esi += 1u;
        gp4::call_regs(0x00549976, c);
        GP4_FIELD(uint8_t, c.ebx, 0) = static_cast<uint8_t>(c.eax);
        c.ebx += 1u;
        c.ecx -= 1u;
    } while (c.ecx != 0u);

    // rep stosb: six 0xff bytes.
    c.edi = 0x00831d13u;
    c.eax = (c.eax & ~0xffu) | 0xffu;
    for (uint32_t i = 0u; i < 6u; ++i) {
        GP4_FIELD(uint8_t, c.edi, i) = 0xffu;
    }
    c.edi += 6u;
    c.ecx = 0u;

    // Collect up to six positions.
    c.esi = 0x007c31dcu;
    c.ebx = 0x00831d13u;
    c.edx = 6u;
    c.ecx = 0x16u;
    for (;;) {
        c.eax = (c.eax & ~0xffu) | GP4_FIELD(uint8_t, c.esi, 0);
        c.eax = c.eax & 0x3fu;
        if (c.eax != 0u) {
            const int32_t weight = GP4_FIELD(int32_t, 0x007c3204u, c.eax * 4u);
            if (weight > -1000) {
                gp4::call_regs(0x0054853f, c);
                if (c.eax == 0xffffffffu) {
                    c.eax = (c.eax & ~0xffu) | GP4_FIELD(uint8_t, c.esi, 0);
                    gp4::call_regs(0x00549976, c);
                    GP4_FIELD(uint8_t, c.ebx, 0) = static_cast<uint8_t>(c.eax);
                    c.ebx += 1u;
                    c.edx -= 1u;
                }
            }
        }
        c.esi += 1u;
        c.ecx -= 1u;
        if (c.ecx == 0u || c.edx == 0u) {
            break;
        }
    }
    GP4_GLOBAL(uint8_t, 0x00831d64) = 0u;
    gp4::call_regs(0x005497e1, c);

    // The dword table i * 0x140 / n.
    c.edi = 0x00831b65u;
    c.ecx = 1u;
    uint32_t arith;
    do {
        c.ebx = GP4_GLOBAL(uint16_t, 0x007c2e96);
        const int32_t product = static_cast<int32_t>(c.ecx * 0x140u);
        c.edx = (product < 0) ? 0xffffffffu : 0u;
        if (c.ebx == 0u) {
            c.eax = 0u;
        } else {
            c.eax = static_cast<uint32_t>(product / static_cast<int32_t>(c.ebx));
            c.edx = static_cast<uint32_t>(product % static_cast<int32_t>(c.ebx));
        }
        GP4_FIELD(uint32_t, c.edi, 0) = c.eax;
        c.edi += 4u;
        c.ecx += 1u;
        arith = gp4::flags::sub16(c.ecx, GP4_GLOBAL(uint16_t, 0x007c2e96));
    } while (static_cast<uint16_t>(c.ecx) <= GP4_GLOBAL(uint16_t, 0x007c2e96));
    c.eflags = gp4::flags::merge(c.eflags, arith);
    *r = c;
}
GP4_IMPL(0x00549106, FUN_00549106, "regs(eax:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=drv_005117d3; gfields={0x007ad8b2:u8{=0,1,1}, 0x007c2e96:u16{=0,1,2,3,5,12,22}, 0x00831b61:ptr[0x200]:bytes, 0x007c31dc*44/1:u8{=0,1,2,3,5,0x16,0x17,0x3f,0x41,0x81,0xc2,0x15}, 0x007c3204*64/4:i32{=-2000,-1000,-999,-1,0,1,5,1000}, 0x007c3260*484/1:u8{=0,1,2,3,5,0x16,0x81,0x82,0x95,0xff}, 0x007c2a48*22/1:u8{=1,2,3,5,0x16,0x41,0x81,0xc1,0xc2,0x95}}")
