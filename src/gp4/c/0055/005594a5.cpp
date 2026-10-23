#include <gp4/gp4.h>
#include <gp4/flags.h>

// Base of the vector block that 0x00553d3d loads / 0x00553d5f stores (ebx in the original). Kept
// behind a call so the offsets below stay displacements from a register.
static __declspec(noinline) uint32_t VectorBlock() {
    return 0x00870640u;
}

// Per-record position update of the track ring: clears the six remainder / step dwords at
// 0x00870658..0x0087066c, sets [0x00934df4] = sign-extended word [0x008705e8] << 8 (the unit) and
// walks the records of 0x160 bytes from [0x00874b10] + 0x160 while edi <= [0x00874b14]. For each
// record 0x00553d3d loads its vector (+0xf0..) into 0x00870640.., then for the three components
// (offset 8, 4, 0) the magnitude of the delta at 0x0087064c.. plus the remainder at 0x00870658.. is
// reduced by the unit as long as it is not below it, adding +-0x100 (the delta's sign) to the step at
// 0x00870664.. each time; the remainder is stored back and the step is added to the component.
// 0x00553d5f writes the vector back to the record. esi is saved and restored; eax is the last
// 0x00553d5f result (the unit when no record is walked), ebx = 0x00870640, edi = the first value past
// the end and the flags are those of the final `cmp edi, [0x00874b14]`.
// FUNCTION: GP4 0x005594a5
void __cdecl FUN_005594a5(gp4::Regs* r) {
    const uint32_t block = VectorBlock();
    uint32_t edi = GP4_GLOBAL(uint32_t, 0x00874b10);

    GP4_FIELD(uint32_t, block, 0x18) = 0u;
    GP4_FIELD(uint32_t, block, 0x1c) = 0u;
    GP4_FIELD(uint32_t, block, 0x20) = 0u;
    GP4_FIELD(uint32_t, block, 0x24) = 0u;
    GP4_FIELD(uint32_t, block, 0x28) = 0u;
    GP4_FIELD(uint32_t, block, 0x2c) = 0u;

    const int32_t unit = static_cast<int32_t>(static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(GP4_GLOBAL(uint16_t, 0x008705e8)))) << 8);
    GP4_GLOBAL(int32_t, 0x00934df4) = unit;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.ebx = block;
    c.eax = static_cast<uint32_t>(unit);

    for (;;) {
        edi += 0x160u;
        if (edi > GP4_GLOBAL(uint32_t, 0x00874b14)) {
            break;
        }

        c.edi = edi;
        gp4::call_regs(0x00553d3d, c);

        for (uint32_t offset = 8u; offset != 0xfffffffcu; offset -= 4u) {
            const int32_t delta = GP4_FIELD(int32_t, block, 0x0c + offset);
            int32_t value = delta;
            if (value < 0) {
                value = static_cast<int32_t>(0u - static_cast<uint32_t>(value));
            }
            value = static_cast<int32_t>(static_cast<uint32_t>(value) + GP4_FIELD(uint32_t, block, 0x18 + offset));
            while (value >= unit) {
                value = static_cast<int32_t>(static_cast<uint32_t>(value) - static_cast<uint32_t>(unit));
                if (GP4_FIELD(int32_t, block, 0x0c + offset) < 0) {
                    GP4_FIELD(uint32_t, block, 0x24 + offset) -= 0x100u;
                } else {
                    GP4_FIELD(uint32_t, block, 0x24 + offset) += 0x100u;
                }
            }
            GP4_FIELD(int32_t, block, 0x18 + offset) = value;
            c.eax = GP4_FIELD(uint32_t, block, 0x24 + offset);
            GP4_FIELD(uint32_t, block, offset) += c.eax;
        }

        c.esi = 0xfffffffcu;
        gp4::call_regs(0x00553d5f, c);
    }

    c.esi = r->esi;
    c.ebx = block;
    c.edi = edi;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(edi, GP4_GLOBAL(uint32_t, 0x00874b14)));
    *r = c;
}
GP4_IMPL(0x005594a5, FUN_005594a5, "regs() -> (eax, ebx, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x008705e8:u16{=1,2,0x10,0x100,0x1000,0x7fff}, 0x00874b10:u32{=0x8943a0,0x894500,0x894660,0x8947c0}, 0x00874b14:u32{=0x8943a0,0x894500,0x894660,0x8947c0,0x894920,0x894a80,0x894be0,0x894d40}, 0x0087064c*3/4:i32[-16384..16384], 0x008943a0*3168/1:u8}")
