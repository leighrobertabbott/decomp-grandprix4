#include <gp4/gp4.h>
#include <gp4/flags.h>
#include <gp4/x87.h>

using gp4::x87::Ext;

static inline void SetLow16(uint32_t& reg, uint32_t value) {
    reg = (reg & 0xffff0000u) | (value & 0xffffu);
}

// `mov eax,[src]; sar eax,1; test word [0x86855c],0x1000; jne; xor ax,ax`: half of a rate, with its
// fractional low word dropped unless bit 12 of [0x86855c] is set.
static inline uint32_t HalfRate(uint32_t rate) {
    uint32_t half = static_cast<uint32_t>(static_cast<int32_t>(rate) >> 1);
    if ((GP4_GLOBAL(uint16_t, 0x0086855c) & 0x1000u) == 0u) {
        half &= 0xffff0000u;
    }
    return half;
}

// `test ax,0xffff; jns; neg ax; shr ax,2; and eax,0xfffe`: byte offset of the 16-bit angle in the Q14 table.
static inline uint32_t TableOffset(uint32_t angle) {
    uint32_t a = angle & 0xffffu;
    if ((a & 0x8000u) != 0u) {
        a = (0u - a) & 0xffffu;
    }
    return (a >> 2) & 0xfffeu;
}

// `mov ax,[eax+0x7c5c5c]` (eax = byte offset).
static inline int16_t TableWord(uint32_t offset) {
    return *reinterpret_cast<const int16_t*>(GP4_ARRAY(const uint8_t, 0x007c5c5c) + offset);
}

// Table lookup scaled by cx: `... mov ax,[eax+0x7c5c5c]; imul cx; mov ax,dx; sar ax,1`. dx keeps the high
// word of the 16-bit product; returns ax.
static inline uint32_t ScaledWord(gp4::Regs& c, uint32_t angle, uint32_t scale) {
    const int32_t product = static_cast<int32_t>(TableWord(TableOffset(angle))) * static_cast<int16_t>(scale);
    const uint32_t high = (static_cast<uint32_t>(product) >> 16) & 0xffffu;
    SetLow16(c.edx, high);
    return static_cast<uint32_t>(static_cast<uint16_t>(static_cast<int16_t>(high) >> 1));
}

// `movsx eax,word [table]; mov edx,0x400; imul edx; shrd eax,edx,0xe; shl eax,8`.
static inline uint32_t TableStep(gp4::Regs& c, uint32_t angle) {
    const int64_t product = static_cast<int64_t>(TableWord(TableOffset(angle))) * 0x400;
    c.edx = static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32);
    c.eax = static_cast<uint32_t>(static_cast<uint64_t>(product) >> 14) << 8;
    return c.eax;
}

// `fmul by fild 0x400 * fild 0x100` (both through the scratch dword 0x6f2bf4), then 0x559dbf on st0.
static Ext ScaleThroughFilter(gp4::Regs& c, const Ext& wave) {
    GP4_GLOBAL(int32_t, 0x006f2bf4) = 0x400;
    const Ext k1 = gp4::x87::ext_i32(GP4_GLOBAL(int32_t, 0x006f2bf4));
    GP4_GLOBAL(int32_t, 0x006f2bf4) = 0x100;
    const Ext k2 = gp4::x87::ext_i32(GP4_GLOBAL(int32_t, 0x006f2bf4));
    c.eax = 0x100u;
    gp4::Regs f = c;
    f.st_in = 1;
    f.st_out = 1;
    f.st_xin_mask = 0;
    f.st_xout_mask = 0;
    gp4::x87::set_in_st(f, 0, wave * (k1 * k2));
    gp4::call_regs(0x00559dbf, f);
    const Ext out = gp4::x87::out_st(f, 0);
    f.st_in = 0;
    f.st_out = 0;
    f.st_xin_mask = 0;
    f.st_xout_mask = 0;
    c = f;
    return out;
}

static inline Ext Angle(uint32_t value) {
    return gp4::x87::ext_i32(static_cast<int32_t>(value)) * gp4::x87::ext(GP4_GLOBAL(double, 0x006f2bdc));
}

// Generates the run of [0x934dfc] (+1) consecutive 0x160-byte records from edi on: per record the build
// state (heading 0x870638, pitch 0x87063c, height 0x870628 with the rates 0x8705cc/0x8705d0) advances,
// 0x55ae63 steps the channel machines, the record gets the Q14-table sin/cos splits of the heading word
// scaled by the widths 0x870608 (+0x4c/+0x4e), 0x870604 (+0xc/+0xe) and 0x87060a (bytes +0x11/+0x13 relative
// to +0xc/+0xe), 0x55a082 fills the rest, the previous record's word +0x14 gets the height step scaled by
// [0x6f2bec], and the position 0x870640/48/44 advances by sin/cos(heading) and sin(pitch) * 2^18 through the
// filter 0x559dbf (or the Q14 table values << 8 when the byte [0x852c38] is clear). 0x55a636 then steps the
// counters and the rates take the pending deltas 0x874b5c/60 when 0x874b64/65 are 0xff.
// FUNCTION: GP4 0x0055b2bf
void __cdecl FUN_0055b2bf(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint32_t, 0x00852d24) = 0u;
    c.eax = GP4_GLOBAL(uint32_t, 0x008705f0);
    GP4_GLOBAL(uint32_t, 0x008705d8) = c.eax;
    GP4_GLOBAL(uint32_t, 0x008705dc) = c.eax;
    GP4_GLOBAL(uint32_t, 0x008705e0) = c.eax;
    gp4::call_regs(0x0055a593, c);
    gp4::call_regs(0x0055ad14, c);

    uint16_t remaining = static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x00934dfc) - 1u);
    GP4_GLOBAL(uint16_t, 0x00934dfc) = remaining;
    GP4_GLOBAL(uint32_t, 0x008705c8) = GP4_GLOBAL(uint32_t, 0x00870628);
    GP4_GLOBAL(uint32_t, 0x00870628) = GP4_GLOBAL(uint32_t, 0x00870638);
    c.eax = HalfRate(GP4_GLOBAL(uint32_t, 0x008705cc));
    GP4_GLOBAL(uint32_t, 0x00870638) += c.eax;
    c.eax = HalfRate(GP4_GLOBAL(uint32_t, 0x008705d0));
    uint32_t pitch = GP4_GLOBAL(uint32_t, 0x0087063c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(pitch, c.eax));
    GP4_GLOBAL(uint32_t, 0x0087063c) = pitch + c.eax;

    for (;;) {
        gp4::call_regs(0x0055ae63, c);

        c.eax = static_cast<uint32_t>(static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x00870628)) >> 16);
        GP4_GLOBAL(uint16_t, 0x00934df8) = static_cast<uint16_t>(c.eax);
        uint8_t* const rec = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi));

        SetLow16(c.ecx, GP4_GLOBAL(uint16_t, 0x00870608));
        GP4_FIELD(uint16_t, rec, 0x60) = static_cast<uint16_t>(c.ecx);
        c.eax = (ScaledWord(c, GP4_GLOBAL(uint16_t, 0x00934df8), c.ecx) << 6) & 0xffffu;
        GP4_FIELD(uint16_t, rec, 0x4c) = static_cast<uint16_t>(c.eax);
        c.eax = (ScaledWord(c, 0x4000u - GP4_GLOBAL(uint16_t, 0x00934df8), c.ecx) << 6) & 0xffffu;
        GP4_FIELD(uint16_t, rec, 0x4e) = static_cast<uint16_t>(c.eax);

        SetLow16(c.ecx, GP4_GLOBAL(uint16_t, 0x00870604));
        GP4_FIELD(uint16_t, rec, 0x62) = static_cast<uint16_t>(c.ecx);
        c.eax = (ScaledWord(c, GP4_GLOBAL(uint16_t, 0x00934df8), c.ecx) << 6) & 0xffffu;
        GP4_FIELD(uint16_t, rec, 0x0c) = static_cast<uint16_t>(c.eax);
        c.eax = (ScaledWord(c, 0x4000u - GP4_GLOBAL(uint16_t, 0x00934df8), c.ecx) << 6) & 0xffffu;
        GP4_FIELD(uint16_t, rec, 0x0e) = static_cast<uint16_t>(c.eax);

        SetLow16(c.ecx, GP4_GLOBAL(uint16_t, 0x0087060a));
        const uint32_t outer_c = ScaledWord(c, GP4_GLOBAL(uint16_t, 0x00934df8), c.ecx);
        SetLow16(c.ebx, outer_c);
        const uint32_t outer_s = ScaledWord(c, 0x4000u - GP4_GLOBAL(uint16_t, 0x00934df8), c.ecx);
        SetLow16(c.ecx, outer_s);
        c.eax = static_cast<uint16_t>(static_cast<int16_t>(GP4_FIELD(uint16_t, rec, 0x0c)) >> 6);
        SetLow16(c.ebx, c.ebx - c.eax);
        c.eax = static_cast<uint16_t>(static_cast<int16_t>(GP4_FIELD(uint16_t, rec, 0x0e)) >> 6);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(c.ecx, c.eax));
        SetLow16(c.ecx, c.ecx - c.eax);
        rec[0x11] = static_cast<uint8_t>(c.ebx);
        rec[0x13] = static_cast<uint8_t>(c.ecx);
        gp4::call_regs(0x0055a082, c);

        const int32_t rise = static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x00870628) - GP4_GLOBAL(uint32_t, 0x008705c8)) >> 16;
        const int64_t slope = static_cast<int64_t>(rise) * GP4_GLOBAL(int32_t, 0x006f2bec);
        c.edx = static_cast<uint32_t>(static_cast<uint64_t>(slope) >> 32);
        c.eax = static_cast<uint32_t>(static_cast<uint64_t>(slope) >> 14);
        GP4_FIELD(uint16_t, rec, -0x14c) = static_cast<uint16_t>(c.eax);

        GP4_GLOBAL(int32_t, 0x0087064c) =
            gp4::x87::fistp32(ScaleThroughFilter(c, gp4::x87::fsin(Angle(GP4_GLOBAL(uint32_t, 0x00870638)))));
        if (GP4_GLOBAL(uint8_t, 0x00852c38) == 0u) {
            const uint32_t heading = static_cast<uint32_t>(static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x00870638)) >> 16);
            GP4_GLOBAL(uint32_t, 0x0087064c) = TableStep(c, 0x4000u - heading);
        }
        GP4_GLOBAL(int32_t, 0x00870654) =
            gp4::x87::fistp32(ScaleThroughFilter(c, gp4::x87::fcos(Angle(GP4_GLOBAL(uint32_t, 0x00870638)))));
        if (GP4_GLOBAL(uint8_t, 0x00852c38) == 0u) {
            const uint32_t heading = static_cast<uint32_t>(static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x00870638)) >> 16);
            GP4_GLOBAL(uint32_t, 0x00870654) = TableStep(c, heading);
        }
        GP4_GLOBAL(int32_t, 0x00870650) =
            gp4::x87::fistp32(ScaleThroughFilter(c, gp4::x87::fsin(Angle(GP4_GLOBAL(uint32_t, 0x0087063c)))));
        if (GP4_GLOBAL(uint8_t, 0x00852c38) == 0u) {
            const uint32_t tilt = static_cast<uint32_t>(static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x0087063c)) >> 16);
            GP4_GLOBAL(uint32_t, 0x00870650) = TableStep(c, 0x4000u - tilt);
        }

        c.eax = GP4_GLOBAL(uint32_t, 0x0087064c);
        GP4_GLOBAL(uint32_t, 0x00870640) += c.eax;
        c.eax = GP4_GLOBAL(uint32_t, 0x00870654);
        GP4_GLOBAL(uint32_t, 0x00870648) += c.eax;
        c.eax = GP4_GLOBAL(uint32_t, 0x00870650);
        const uint32_t z = GP4_GLOBAL(uint32_t, 0x00870644);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(z, c.eax));
        GP4_GLOBAL(uint32_t, 0x00870644) = z + c.eax;
        gp4::call_regs(0x0055a636, c);

        if (GP4_GLOBAL(uint8_t, 0x00874b64) == 0xffu) {
            c.eax = GP4_GLOBAL(uint32_t, 0x00874b5c);
            GP4_GLOBAL(uint32_t, 0x008705cc) += c.eax;
        }
        if (GP4_GLOBAL(uint8_t, 0x00874b65) == 0xffu) {
            c.eax = GP4_GLOBAL(uint32_t, 0x00874b60);
            GP4_GLOBAL(uint32_t, 0x008705d0) += c.eax;
        }
        GP4_GLOBAL(uint32_t, 0x00852d24) += 1u;
        c.edi += 0x160u;
        remaining = static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x00934dfc) - 1u);
        GP4_GLOBAL(uint16_t, 0x00934dfc) = remaining;
        if (static_cast<int16_t>(remaining) < 0) {
            break;
        }

        c.eax = GP4_GLOBAL(uint32_t, 0x008705cc);
        GP4_GLOBAL(uint32_t, 0x00870638) += c.eax;
        GP4_GLOBAL(uint32_t, 0x008705c8) = GP4_GLOBAL(uint32_t, 0x00870628);
        c.eax = GP4_GLOBAL(uint32_t, 0x008705cc);
        GP4_GLOBAL(uint32_t, 0x00870628) += c.eax;
        c.eax = GP4_GLOBAL(uint32_t, 0x008705d0);
        pitch = GP4_GLOBAL(uint32_t, 0x0087063c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(pitch, c.eax));
        GP4_GLOBAL(uint32_t, 0x0087063c) = pitch + c.eax;
    }

    c.eax = HalfRate(GP4_GLOBAL(uint32_t, 0x008705cc));
    GP4_GLOBAL(uint32_t, 0x00870638) += c.eax;
    c.eax = HalfRate(GP4_GLOBAL(uint32_t, 0x008705d0));
    pitch = GP4_GLOBAL(uint32_t, 0x0087063c);
    const uint32_t flags = gp4::flags::add32(pitch, c.eax);
    GP4_GLOBAL(uint32_t, 0x0087063c) = pitch + c.eax;
    GP4_GLOBAL(uint16_t, 0x008705f8) = GP4_GLOBAL(uint16_t, 0x008705ac);
    GP4_GLOBAL(uint8_t, 0x00874b64) = 0u;
    GP4_GLOBAL(uint8_t, 0x00874b65) = 0u;

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x0055b2bf, FUN_0055b2bf, "regs(edx:u32, ebp:u32, esi:u32, edi:ptr[0x800]+0x160:bytes) -> (eax, ebx, ecx, edx, ebp, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=seed_0062d1b4+nib_00870618+chan_0055ae63+mask_0055a082; gfields={0x00934dfc:u16{=0,1,2,3,0xffff}, 0x00852c38:u8{0,0,1}, 0x00874b64:u8{0xff,0,1}, 0x00874b65:u8{0xff,0,1}}")
