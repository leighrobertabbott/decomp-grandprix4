#include <gp4/gp4.h>
#include <gp4/x87.h>

// FUNCTION: GP4 0x0052659d
// Hand-written register routine (ebx = a record of five signed words; esi becomes the car record
// [0x679d30]). Sets the three angles 0x679b90/0x679b5c, 0x679b5e and 0x891510 from the words
// 0x679c18/0x679c1a(+[0x875208])/0x679c1c: unless [0x679bdc] is set or byte [0x95416a] is 1, the third
// is word 0x679c1c minus the 0x41b3d9 response (also kept in [0x6f2c08]) and the second gets
// round(f64 +0x18 of the car's 0x6020b0 slot) >> 8 added; otherwise the third is |0x679c1c| minus
// [0x89150c] (floored at 0) with the sign of 0x679c1c. After 0x52728c / 0x51e5b2 the vector
// 0x8754c4..cc = 8 * the record words (+ round(slot f64 +0/+8/+0x10) >> 5 on the first path, the
// middle one rounded towards zero) goes through 0x51ea73; the results plus 0x679c0c/10/14 (and
// [0x95417c]) give 0x7a8dd4/d8/dc, and 0x9e1794 = 0x7a8dd8 - 8 * word +6 of the car's segment record
// (+0x1c). Finally 0x52652c adds the record words +6/+8/+0xa: eax, edx, ebp and the flags are its.
// ecx is the slot address on the first path, else unchanged.
void __cdecl FUN_0052659d(gp4::Regs* r) {
    const uint8_t* rec = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(r->ebx));
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.esi = GP4_GLOBAL(uint32_t, 0x00679d30);

    const bool live = GP4_GLOBAL(uint32_t, 0x00679bdc) == 0u && GP4_GLOBAL(uint8_t, 0x0095416a) != 1u;
    if (live) {
        const uint16_t a = GP4_GLOBAL(uint16_t, 0x00679c18);
        GP4_GLOBAL(uint16_t, 0x00679b90) = a;
        GP4_GLOBAL(uint16_t, 0x00679b5c) = a;
        GP4_GLOBAL(uint16_t, 0x00679b5e) =
            static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x00679c1a) + GP4_GLOBAL(uint16_t, 0x00875208));
        c.eax = static_cast<uint32_t>(static_cast<int32_t>(GP4_GLOBAL(int16_t, 0x00679c1c)));
        c.edx = GP4_GLOBAL(uint32_t, 0x00874fb4) == 0u ? 0xffffffffu : 0u;
        gp4::call_regs(0x0041b3d9, c);
        GP4_GLOBAL(uint32_t, 0x006f2c08) = c.eax;
        GP4_GLOBAL(uint16_t, 0x00891510) =
            static_cast<uint16_t>(static_cast<uint16_t>(0u - c.eax) + GP4_GLOBAL(uint16_t, 0x00679c1c));
        gp4::call_regs(0x00409ab1, c);
        c.ecx = c.eax;
        const double* slot = reinterpret_cast<const double*>(static_cast<uintptr_t>(c.ecx));
        GP4_GLOBAL(int32_t, 0x006f2bf8) = gp4::x87::fistp32(slot[3]);
        GP4_GLOBAL(uint16_t, 0x00679b5e) = static_cast<uint16_t>(
            GP4_GLOBAL(uint16_t, 0x00679b5e) + static_cast<uint16_t>(GP4_GLOBAL(int32_t, 0x006f2bf8) >> 8));
    } else {
        GP4_GLOBAL(uint16_t, 0x00679b5e) =
            static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x00679c1a) + GP4_GLOBAL(uint16_t, 0x00875208));
        const uint16_t a = GP4_GLOBAL(uint16_t, 0x00679c18);
        GP4_GLOBAL(uint16_t, 0x00679b90) = a;
        GP4_GLOBAL(uint16_t, 0x00679b5c) = a;
        int32_t v = GP4_GLOBAL(int16_t, 0x00679c1c);
        if (v < 0) {
            v = -v;
        }
        v = static_cast<int32_t>(static_cast<uint32_t>(v) - GP4_GLOBAL(uint32_t, 0x0089150c));
        if (v < 0) {
            v = 0;
        }
        if (GP4_GLOBAL(int16_t, 0x00679c1c) < 0) {
            v = static_cast<int32_t>(0u - static_cast<uint32_t>(v));
        }
        GP4_GLOBAL(uint16_t, 0x00891510) = static_cast<uint16_t>(v);
    }

    gp4::call_regs(0x0052728c, c);
    gp4::call_regs(0x0051e5b2, c);
    GP4_GLOBAL(int32_t, 0x008754c4) = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(rec)) << 3;
    GP4_GLOBAL(int32_t, 0x008754c8) = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(rec + 2)) << 3;
    GP4_GLOBAL(int32_t, 0x008754cc) = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(rec + 4)) << 3;

    if (GP4_GLOBAL(uint32_t, 0x00679bdc) == 0u && GP4_GLOBAL(uint8_t, 0x0095416a) != 1u) {
        gp4::call_regs(0x00409ab1, c);
        c.ecx = c.eax;
        const double* slot = reinterpret_cast<const double*>(static_cast<uintptr_t>(c.ecx));
        GP4_GLOBAL(int32_t, 0x006f2bf8) = gp4::x87::fistp32(slot[0]);
        GP4_GLOBAL(int32_t, 0x008754c4) += GP4_GLOBAL(int32_t, 0x006f2bf8) >> 5;
        GP4_GLOBAL(int32_t, 0x006f2bf8) = gp4::x87::fistp32(slot[1]);
        const int32_t y = GP4_GLOBAL(int32_t, 0x006f2bf8);
        uint32_t m = static_cast<uint32_t>(y);
        if (y < 0) {
            m = 0u - m;
        }
        m = static_cast<uint32_t>(static_cast<int32_t>(m) >> 5);
        if (y < 0) {
            m = 0u - m;
        }
        GP4_GLOBAL(uint32_t, 0x008754c8) += m;
        GP4_GLOBAL(int32_t, 0x006f2bf8) = gp4::x87::fistp32(slot[2]);
        GP4_GLOBAL(int32_t, 0x008754cc) += GP4_GLOBAL(int32_t, 0x006f2bf8) >> 5;
    }

    gp4::call_regs(0x0051ea73, c);
    GP4_GLOBAL(uint32_t, 0x007a8dd4) = GP4_GLOBAL(uint32_t, 0x008754ac) + GP4_GLOBAL(uint32_t, 0x00679c0c);
    const uint32_t y = GP4_GLOBAL(uint32_t, 0x00679c10) + GP4_GLOBAL(uint32_t, 0x008754b0) + GP4_GLOBAL(uint32_t, 0x0095417c);
    GP4_GLOBAL(uint32_t, 0x007a8dd8) = y;
    const uint32_t segment = GP4_FIELD(uint32_t, GP4_GLOBAL(uint32_t, 0x00679d30), 0x1c);
    GP4_GLOBAL(uint32_t, 0x009e1794) =
        y - (static_cast<uint32_t>(static_cast<int32_t>(GP4_FIELD(int16_t, segment, 6))) << 3);
    GP4_GLOBAL(uint32_t, 0x007a8ddc) = GP4_GLOBAL(uint32_t, 0x008754b4) + GP4_GLOBAL(uint32_t, 0x00679c14);

    c.ebx = r->ebx;
    gp4::call_regs(0x0052652c, c);

    r->eax = c.eax;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x0052659d, FUN_0052659d, "regs(ebx:ptr[0x10]:bytes, ecx:u32) -> (eax, ecx, edx, esi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00679d30:ptr[0x420]:layout=car_0042ba87+slot_0041b3d9, 0x00679bdc:u32{=0,0,1}, 0x0095416a:u8{=0,1,2}, 0x00874fb4:u32{=0,1}, 0x006020b0*22/0x60:f64[-1000000..1000000], 0x006020b8*22/0x60:f64[-1000000..1000000], 0x006020c0*22/0x60:f64[-1000000..1000000], 0x006020c8*22/0x60:f64[-1000000..1000000], 0x006020d8*22/0x60:f64[-1000000..1000000], 0x00875200:u32, 0x00875204:u32}")
