#include <gp4/gp4.h>

// Per-frame / reset driver of the car in esi (edi = its track segment): records the car and
// segment pointers, clears the frame accumulators and the four 0x300-byte wheel records at
// 0x6380d8, then runs the original sub-steps in their fixed order through their addresses.
// The routine is a pushal/popal wrapper: every register is handed from callee to callee
// (each original step sees the registers and flags the previous one left), and the caller
// gets its registers back except eax = [0x601db0] (loaded before pushal); the flags are
// those of the last flag writer inside.

namespace {

const uint32_t kArith = 0x8d5u;  // CF PF AF ZF SF OF

inline uint32_t parity_flag(uint32_t v) {
    v &= 0xffu;
    v ^= v >> 4;
    v ^= v >> 2;
    v ^= v >> 1;
    return (v & 1u) ? 0u : 0x4u;
}

// TEST / AND / OR: CF = OF = AF = 0.
inline void flags_logic(gp4::Regs& c, uint32_t result, uint32_t sign) {
    uint32_t f = parity_flag(result);
    if (result == 0) f |= 0x40u;
    if (result & sign) f |= 0x80u;
    c.eflags = (c.eflags & ~kArith) | f;
}

// CMP a, b at the width given by mask / sign bit.
inline void flags_sub(gp4::Regs& c, uint32_t a, uint32_t b, uint32_t mask, uint32_t sign) {
    a &= mask;
    b &= mask;
    const uint32_t r = (a - b) & mask;
    uint32_t f = parity_flag(r);
    if (a < b) f |= 0x1u;
    if ((a ^ b ^ r) & 0x10u) f |= 0x10u;
    if (r == 0) f |= 0x40u;
    if (r & sign) f |= 0x80u;
    if ((a ^ b) & (a ^ r) & sign) f |= 0x800u;
    c.eflags = (c.eflags & ~kArith) | f;
}

// SAR r32, 16 (pinned oracle model: CF = last bit out, OF = AF = 0).
inline void flags_sar16(gp4::Regs& c, uint32_t value, uint32_t result) {
    uint32_t f = parity_flag(result) | ((value >> 15) & 1u);
    if (result == 0) f |= 0x40u;
    if (result & 0x80000000u) f |= 0x80u;
    c.eflags = (c.eflags & ~kArith) | f;
}

inline uint8_t* car_of(const gp4::Regs& c) {
    return reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.esi));
}

inline void step(gp4::Regs& c, uintptr_t addr) {
    gp4::call_regs(addr, c);
}

}  // namespace

// FUNCTION: GP4 0x00418138
void __cdecl FUN_00418138(gp4::Regs* r) {
    const uint32_t frame = GP4_GLOBAL(uint32_t, 0x00601db0);
    GP4_GLOBAL(uint32_t, 0x00601db4) = frame;

    gp4::Regs c = *r;
    c.eax = frame;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint32_t, 0x00622918) = 0;
    GP4_GLOBAL(uint32_t, 0x00601a74) = c.esi;
    GP4_GLOBAL(uint32_t, 0x00601a78) = c.edi;
    GP4_GLOBAL(uint32_t, 0x00638e04) = c.edi;
    GP4_GLOBAL(uint32_t, 0x00639220) = c.edi;
    step(c, 0x0041804b);

    c.eax = GP4_GLOBAL(uint32_t, 0x00603854);
    GP4_GLOBAL(uint32_t, 0x0060384c) = c.eax;
    {
        uint8_t* car = car_of(c);
        const uint32_t v = GP4_FIELD(uint32_t, car, 0x3c);
        c.eax = static_cast<uint32_t>(static_cast<int32_t>(v) >> 16);
        GP4_FIELD(uint16_t, car, 0x180) = static_cast<uint16_t>(c.eax);
        flags_sar16(c, v, c.eax);
    }
    step(c, 0x004104b8);

    GP4_GLOBAL(uint32_t, 0x00607b00) = 0;
    GP4_GLOBAL(uint32_t, 0x00607b04) = 0;
    GP4_GLOBAL(uint32_t, 0x00607b08) = 0;
    GP4_GLOBAL(uint32_t, 0x00607b0c) = 0;
    GP4_GLOBAL(uint32_t, 0x00607b10) = 0;
    GP4_GLOBAL(uint32_t, 0x00607b14) = 0;
    GP4_GLOBAL(uint32_t, 0x0062f880) = 0x4000;
    GP4_GLOBAL(uint32_t, 0x0062fb54) = 0x4000;
    GP4_FIELD(uint16_t, car_of(c), 0x270) = 0x4000;
    GP4_GLOBAL(uint8_t, 0x00622485) = 0xff;
    c.eax = GP4_GLOBAL(uint32_t, 0x0062fb64);
    GP4_GLOBAL(uint32_t, 0x0062fb6c) = c.eax;
    c.eax = GP4_GLOBAL(uint32_t, 0x0062fb60);
    GP4_GLOBAL(uint32_t, 0x0062fb68) = c.eax;
    GP4_GLOBAL(uint8_t, 0x006228c1) = 0xff;
    GP4_GLOBAL(uint32_t, 0x00638d1c) = 0;
    GP4_GLOBAL(uint32_t, 0x00638cd8) = 0;
    GP4_GLOBAL(uint32_t, 0x00638cdc) = 0;
    GP4_GLOBAL(uint32_t, 0x00638ce0) = 0;
    GP4_GLOBAL(uint32_t, 0x00637f60) = 0;
    GP4_GLOBAL(uint32_t, 0x00637f78) = 0;
    GP4_GLOBAL(uint32_t, 0x00637f64) = 0;
    GP4_GLOBAL(uint32_t, 0x00637f68) = 0;
    GP4_GLOBAL(uint32_t, 0x00637f70) = 0;
    GP4_GLOBAL(uint32_t, 0x00637f74) = 0;
    GP4_GLOBAL(uint32_t, 0x00637f6c) = 0;
    GP4_GLOBAL(uint32_t, 0x00638d40) = 0;
    GP4_GLOBAL(uint16_t, 0x00639644) = 0;
    GP4_GLOBAL(uint8_t, 0x00638d62) = 0;
    GP4_GLOBAL(uint8_t, 0x00638d63) = 0;
    GP4_GLOBAL(uint32_t, 0x00638d44) = 0;
    GP4_GLOBAL(uint32_t, 0x00638d30) = 0;
    GP4_GLOBAL(uint32_t, 0x0062fbec) = 0;
    GP4_GLOBAL(uint32_t, 0x00638d20) = 0;
    GP4_GLOBAL(uint32_t, 0x006258bc) = 0;
    GP4_GLOBAL(uint32_t, 0x00638dc4) = 0;
    GP4_GLOBAL(uint32_t, 0x00638dc8) = 0;
    GP4_GLOBAL(uint32_t, 0x00638d54) = 0;
    GP4_GLOBAL(uint32_t, 0x00638d58) = 0;
    GP4_GLOBAL(uint32_t, 0x00638d5c) = 0;
    GP4_GLOBAL(uint16_t, 0x00638d64) = 0;
    GP4_GLOBAL(uint16_t, 0x00638d66) = 0;
    GP4_GLOBAL(uint16_t, 0x00638d68) = 0;
    GP4_GLOBAL(uint32_t, 0x00601d1c) = 0;
    GP4_GLOBAL(uint32_t, 0x00601d20) = 0;
    GP4_GLOBAL(uint32_t, 0x00601fe8) = 0;
    GP4_GLOBAL(uint32_t, 0x00601ff0) = 0;
    GP4_GLOBAL(uint32_t, 0x00601fec) = 0;
    GP4_GLOBAL(uint32_t, 0x00601ff4) = 0;
    GP4_GLOBAL(uint32_t, 0x00601ac0) = 0;
    GP4_GLOBAL(uint32_t, 0x00601d44) = 0;
    GP4_GLOBAL(uint32_t, 0x00601d48) = 0;
    GP4_GLOBAL(uint32_t, 0x00601d4c) = 0;
    GP4_GLOBAL(uint32_t, 0x00601d40) = 0x4000;
    GP4_GLOBAL(uint8_t, 0x00603c34) = 0;

    uint8_t* const wheels = GP4_ARRAY(uint8_t, 0x006380d8);  // four 0x300-byte records
    c.ebx = 0x006380d8;
    wheels[0x2e] = 0;
    wheels[0x32e] = 0;
    wheels[0x62e] = 0;
    wheels[0x92e] = 0;
    step(c, 0x00417db1);

    GP4_GLOBAL(uint16_t, 0x00638d6a) = GP4_FIELD(uint16_t, car_of(c), 0xee);
    GP4_GLOBAL(uint16_t, 0x00603d90) = 0;
    step(c, 0x00417b84);

    GP4_GLOBAL(uint8_t, 0x00625ab8) = 0;
    GP4_GLOBAL(uint8_t, 0x00625ab9) = 0;
    GP4_GLOBAL(uint8_t, 0x00625abb) = 0;
    GP4_GLOBAL(uint8_t, 0x00625aba) = 0;
    GP4_GLOBAL(uint32_t, 0x00624244) = 0;
    GP4_GLOBAL(uint32_t, 0x00624248) = 0;
    step(c, 0x00417774);

    GP4_GLOBAL(uint8_t, 0x00601f1c) = 0;
    {
        uint16_t speed = GP4_FIELD(uint16_t, car_of(c), 0x9a);
        if (static_cast<int16_t>(speed) < 0) {
            speed = static_cast<uint16_t>(0u - speed);
        }
        const uint16_t limit = GP4_GLOBAL(uint16_t, 0x00602c08);
        flags_sub(c, speed, limit, 0xffffu, 0x8000u);
        if (speed < limit) {
            GP4_GLOBAL(uint8_t, 0x00601f1c) = 0xff;
        }
        c.eax = (c.eax & 0xffff0000u) | speed;
    }
    step(c, 0x0041cde4);

    GP4_GLOBAL(uint8_t, 0x00625ab8) = 0;
    GP4_GLOBAL(uint8_t, 0x00625ab9) = 0;
    GP4_GLOBAL(uint8_t, 0x00625aba) = 0;
    step(c, 0x0041d645);
    step(c, 0x0041d8ab);
    step(c, 0x00401fe0);
    step(c, 0x0041d86e);
    step(c, 0x00416559);
    step(c, 0x0041658b);

    {
        const uint16_t w = GP4_GLOBAL(uint16_t, 0x00639642);
        GP4_GLOBAL(uint16_t, 0x006034d0) = w;
        c.eax = (c.eax & 0xffff0000u) | w;
    }
    const uint8_t replay = GP4_GLOBAL(uint8_t, 0x00622424);
    flags_logic(c, replay, 0x80u);
    if (replay != 0) {
        step(c, 0x0041ac8b);
        step(c, 0x00414f8c);
        {
            uint8_t* car = car_of(c);
            GP4_GLOBAL(uint16_t, 0x00638d20) = 0;
            GP4_FIELD(uint16_t, car, 0xb4) = 0;
            GP4_GLOBAL(uint32_t, 0x0063803c) = 0;
            GP4_FIELD(uint32_t, car, 0x3c) = 0;
            GP4_GLOBAL(uint32_t, 0x00602fcc) = 0;
            GP4_GLOBAL(uint32_t, 0x00602fd0) = 0;
            GP4_GLOBAL(uint32_t, 0x00602fd4) = 0;
            GP4_GLOBAL(uint32_t, 0x00623eb8) = 0;
            GP4_GLOBAL(uint32_t, 0x00623ebc) = 0;
            GP4_GLOBAL(uint32_t, 0x00623ec0) = 0;
            GP4_GLOBAL(uint32_t, 0x00637f68) = 0;
            GP4_GLOBAL(uint32_t, 0x00637f70) = 0;
            GP4_GLOBAL(uint32_t, 0x00637f74) = 0;
            GP4_FIELD(uint8_t, car, 0x162) &= 0xfdu;
            GP4_FIELD(uint8_t, car, 0x203) &= 0xbfu;
        }
        uint8_t* const end = GP4_ARRAY(uint8_t, 0x00638cd8);
        for (uint8_t* wheel = wheels; wheel != end; wheel += 0x300) {
            GP4_FIELD(uint32_t, wheel, 0x34) = 0;
            GP4_FIELD(uint32_t, wheel, 0x38) = 0;
            c.eax = GP4_GLOBAL(uint32_t, 0x00602d8c);
            GP4_FIELD(uint32_t, wheel, 0xe8) = c.eax;
            c.eax = GP4_GLOBAL(uint32_t, 0x00602dbc);
            GP4_FIELD(uint32_t, wheel, 0xe4) = c.eax;
        }
        c.ebx = 0x00638cd8;
        flags_sub(c, 0, 0, 0xffffffffu, 0x80000000u);  // cmp ebx,0x638cd8 at loop exit
        GP4_GLOBAL(uint32_t, 0x00637fa0) = 0;
        step(c, 0x00415841);
        step(c, 0x004158a8);
        step(c, 0x004174e7);
        step(c, 0x00416487);
        step(c, 0x00416cfd);
        step(c, 0x0041970f);
        step(c, 0x0041782a);
        step(c, 0x0041d770);
    } else {
        uint8_t* car = car_of(c);
        if ((GP4_FIELD(uint8_t, car, 0x7a) & 0x10u) == 0 && (GP4_FIELD(uint8_t, car, 0x25f) & 0x40u) == 0) {
            if (GP4_FIELD(uint8_t, car, 0x25f) & 0x80u) {
                flags_logic(c, 0x80u, 0x80u);  // test byte [esi+0x25f],0x80
                c.eax = 0;
                step(c, 0x00433ff8);
                if (c.eflags & gp4::CF) {
                    car = car_of(c);
                    GP4_FIELD(uint8_t, car, 0x25f) &= 0x7fu;
                    GP4_FIELD(uint8_t, car, 0x25f) |= 0x40u;
                    GP4_FIELD(uint8_t, car, 0x203) &= 0xfdu;
                    GP4_FIELD(uint8_t, car, 0x7a) |= 0x20u;
                    flags_logic(c, GP4_FIELD(uint8_t, car, 0x7a), 0x80u);
                    GP4_GLOBAL(uint8_t, 0x0062f8f0) = 0xff;
                    step(c, 0x00418097);
                } else {
                    c.ebp = 0;
                    step(c, 0x00414a4e);
                }
            } else if ((GP4_FIELD(uint8_t, car, 0xcc) & 0x40u) != 0 && GP4_FIELD(uint32_t, car, 0xf0) != 0 &&
                       static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x0066d814) - GP4_FIELD(uint32_t, car, 0xf0)) >= 0) {
                if ((GP4_FIELD(uint8_t, car, 0x203) & 2u) != 0 && GP4_FIELD(uint8_t, car, 0x1f6) != 0) {
                    GP4_FIELD(uint8_t, car, 0x1f6) -= 1;
                    GP4_FIELD(uint32_t, car, 0xf0) = GP4_GLOBAL(uint32_t, 0x0066d814) + 0x3a98u;
                } else {
                    flags_logic(c, 0, 0x80u);  // the zero test that selected this path
                    step(c, 0x00418100);
                    c.ebp = 0xffffffffu;
                    step(c, 0x00414a4e);
                    GP4_FIELD(uint8_t, car_of(c), 0x25f) |= 0x80u;
                }
            }
        }

        car = car_of(c);
        const uint8_t pitting = GP4_FIELD(uint8_t, car, 0x7a) & 0x20u;
        if (pitting != 0) {
            flags_logic(c, pitting, 0x80u);
            step(c, 0x00414cc2);
        } else {
            const uint8_t bit = GP4_FIELD(uint8_t, car, 0xe5) & 4u;
            flags_logic(c, bit, 0x80u);
            if (bit != 0) {
                step(c, 0x004149f4);
            }
        }
        step(c, 0x0041e192);
        step(c, 0x00414f8c);
        step(c, 0x004157ec);
        step(c, 0x004168fd);
        step(c, 0x004136b1);
        step(c, 0x004158a8);
        step(c, 0x004174e7);
        step(c, 0x00416487);
        step(c, 0x00416cfd);

        car = car_of(c);
        const uint8_t retired = GP4_FIELD(uint8_t, car, 0xcc) & 4u;
        if (retired != 0) {
            flags_logic(c, retired, 0x80u);
            step(c, 0x00421ca5);
        } else {
            uint8_t* const obj = GP4_ARRAY(uint8_t, 0x0063bd7c) + GP4_FIELD(uint8_t, car, 0x25e) * 0x78u;
            c.eax = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj));
            const uint32_t link = GP4_FIELD(uint32_t, obj, 0x74);
            flags_sub(c, link, 0xffffffffu, 0xffffffffu, 0x80000000u);
            if (link != 0xffffffffu) {
                GP4_GLOBAL(uint8_t, 0x0060827f) = 0xff;
                step(c, 0x00421ca5);
                GP4_GLOBAL(uint8_t, 0x0060827f) = 0;
                step(c, 0x00421dc7);
            }
            step(c, 0x004198c7);
        }
        step(c, 0x0041d0e8);
        step(c, 0x0041a686);

        bool watched;
        const uint32_t self = c.esi;
        if (self == GP4_GLOBAL(uint32_t, 0x00679d30)) {
            watched = true;
        } else if (GP4_GLOBAL(uint8_t, 0x007c2e6c) == 0) {
            watched = false;
            flags_sub(c, 0, 0, 0xffu, 0x80u);
        } else if (self == GP4_GLOBAL(uint32_t, 0x0066d820)) {
            watched = true;
        } else {
            const uint32_t other = GP4_GLOBAL(uint32_t, 0x0066d82c);
            watched = self == other;
            if (!watched) {
                flags_sub(c, self, other, 0xffffffffu, 0x80000000u);
            }
        }
        if (watched) {
            flags_sub(c, 0, 0, 0xffffffffu, 0x80000000u);
            step(c, 0x0041b035);
            step(c, 0x0041b0ed);
        }
        step(c, 0x004190d7);
        step(c, 0x00438bc1);
        step(c, 0x00417e2b);
        step(c, 0x00416559);
        c.eax = GP4_GLOBAL(uint32_t, 0x0062fb54);
        GP4_FIELD(uint16_t, car_of(c), 0x270) = static_cast<uint16_t>(c.eax);
        step(c, 0x0041782a);
        step(c, 0x0041d770);
        step(c, 0x00417fc5);
        step(c, 0x0041a76c);
        step(c, 0x00418942);
        step(c, 0x00435854);
    }

    r->eax = frame;
    r->eflags = (r->eflags & ~kArith) | (c.eflags & kArith);
}
GP4_IMPL(0x00418138, FUN_00418138, "regs(esi:ptr[0x420]:layout=rec_0043259c+rec_004414a8+car_00418756+rec_00413dd5+rec_00414562+car_004149f4+car_00411109+rec_00413d01+rec_00412b88+rec_0041b950+rec_0041bb36+rec_00426947+car_0041aea9+car_004168fd+car_0042ba87+rec_00418c68+rec_004190d7+rec_00417fc5+car_0041e500+slot_00418942+rec_004195e1+car_00420d3f+car_00420a21+rec_004105c7+car_00402db6+rec_0041325b+car_004168fd+rec_0041b950+car_0041aea9+rec_004132e5+rec_00412b88+rec_00419220+car_00416ec9+rec_004178e0+car_00420d3f+rates_0041073d+car_004198c7+car_0041d795+rec_0041bb36+car_0041aea9+gears_0041034e+car_00414f8c+car_0043c677+rec_004295fe, edi:rec[0x8943a0,0x160,0..11]) -> (eax, cf, pf, af, zf, sf, of); globals=layout=state_00433ff8+state_0041246e+state_004178e0+recs_006380d8+telem_00418942+state_00413d01+state_0043c1ba+state_004320f2+state_00416fce+ring_008943a0+words_008943a0+geom_008943a0+state_00413dd5+list_0066fe3c+state_00413f28+state_0041416e+state_00426091+cache_00426091+opt_00625a53+rows_00434044+flags_0066d909+state_0041bce9+state_0041b950+rel_0042c0c4+state_0043c677+pit_0040d9e6+trk_007ad894+state_00427880+state_00426947+frac_00624790+state_0041242f+thr_007c28bc+view_00609860+trig_00622e98+pos_0041ccd0+state_0041b035+wheels_0041a686+wheels_004190d7+state_00417fc5+state_0041e500+state_00418756+state_0040edc3+state_004209ae+state_00427880+ring_00405a12+links_00405a12+state_00416fce+steps_004198c7+state_0041c145+state_004195e1+state_0041b600+state_0041bd28+engine_004198c7+gain_0041b852+state_00405489+state_004105c7+integ_004200a7+engine_00413606+bank_004279ab+state_0041062a+tune_004057cf+state_00404ed0+state_00404f33+state_00404e9c+drive_004054e6+state_00416708+recs_006380d8+state_004208bd+state_004094e3+idle_00420a21+view_00609860+trig_00622e98+pos_0041ccd0+state_0041f489+state_0041b950+state_00411109+state_0041b600+frac_00624790+state_0041b7e2+state_00416fce+state_0041242f+state_0066d8c0+sums_0041a236+state_00416dec+state_0041a2ec+state_0041416e+state_00412b88+state_00419220+state_004193fa+state_0041931d+tyre_00601510+floor_00603498+state_00413397+wheel_004193fa+sel_0041b5b6+bits_004171b6+bits_004171f9+tyre_0041724d+state_00417415+gain_0062f880+state_00419afd+dw_00419d76+spin_0041f28d+wheel_004205a0+lim_00420e6b+state_0041f613+state_004209ae+state_0042027f+state_00420e1d+lim_00420bf9+state_004178e0+sums_00419f9e+curves_0062ecb0+dw_0041c027+state_0041bce9+state_0041bd56+state_0041bbef+state_0041bd28+div_0041bc3a+wheel_006380d8+state_0041befb+state_0041c145+state_0041c228+state_0041a619+const_006258b8+aero_00637f38+bounds_0041970f+wheels_00420d3f+gain_0041b852+engine_004198c7+tyre_004198c7+steps_004198c7+state_00424625+objv_0063bd7c+recs_0063bd7c+state_00422056+state_004238ac+trackgeo_008943a0+tbl_00868598+state_00406b0a+ring_00406ac7+bounds_00406a57+ring_00405a12+links_00405a12+gridlinks_008943a0+state_0040759e+trackfar_008943a0+seg_00424e1b+seg_0043b127+state_0042458b+blk_00424553+tag_0042456e+view_00609860+state_0042430b+state_00422ac2+state_00424011+state_00422397+recs_00621aa0+state_004250b9+state_004250f1+state_00422bc9+state_00421fc3+state_0042320a+divide_00609834+state_004240ff+gain_004240ff+state_00421a06+objs_00424e7f+list_0062a048+ring_008943a0+records_008943a0+multiply_0040ce7b+words_008943a0+state_004094e3+state_00406b0a+ring_00406ac7+bounds_00406a57+ring_00405a12+links_00405a12+pit_00406dbb+segflag_004381ab+state_004381ab+trackgeo_008943a0+state_0040705f+frac_0040705f+state_00407af6+state_0040759e+trackfar_008943a0+state_0041dbb0+state_0040342a+tbl_00868598+steps_0041dada+state_0041d996+state_0041d9b6+mesh_00453330+state_0041d9eb+state_0041da34+win_0041e069+mesh_0041e192+state_00444517; gfields={0x00603854:u32[0x440..0x580], 0x00601330:u32{=0x4000,0x6000,0x3000}, 0x00622424:u8{=0,0,1,0xff}}; maxinsn=6000000; wall=1500")
