#include <gp4/gp4.h>

// The four 0x300-byte records at 0x006380d8, addressed through a base register as the original does
// (`mov ebx, 0x6380d8`).
static __declspec(noinline) uint8_t* cornerRecords() {
    return GP4_ARRAY(uint8_t, 0x006380d8);
}

// The two end-of-frame finishers, kept as separate direct calls (a merged call would select the address).
static __declspec(noinline) void finishReplay(gp4::Regs& c) { gp4::call_regs(0x0041a2ec, c); }
static __declspec(noinline) void finishNormal(gp4::Regs& c) { gp4::call_regs(0x0041a463, c); }

// `mov eax, [0x6228b4] ; mul dword [0x6228ac] ; mov [0x60384c], eax`: edx:eax = chunk * step.
static inline void loadSpan(gp4::Regs& c) {
    const uint64_t product = static_cast<uint64_t>(GP4_GLOBAL(uint32_t, 0x006228b4)) * GP4_GLOBAL(uint32_t, 0x006228ac);
    c.eax = static_cast<uint32_t>(product);
    c.edx = static_cast<uint32_t>(product >> 32);
    GP4_GLOBAL(uint32_t, 0x0060384c) = c.eax;
}

// Normal-play counterpart of 0x0041970f: clears the frame accumulators, splits the time span [0x0060384c]
// into [0x006228ac]-sized steps (rounded) and runs the full car update chain once per chunk of at most
// [0x006228b0] steps, with [0x0060384c] = chunk * [0x006228ac] for each pass; [esi+0xc] receives
// [0x00638030] + [0x00638dd0] after every pass. The span is restored at the end; the registers and flags
// are those the last callee (0x0041a2ec or 0x0041a463, chosen by byte [0x00603700]) leaves.
// FUNCTION: GP4 0x004198c7
void __cdecl FUN_004198c7(gp4::Regs* r) {
    uint8_t* car = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->esi));
    const uint32_t span = GP4_GLOBAL(uint32_t, 0x0060384c);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    GP4_GLOBAL(uint32_t, 0x006035f4) = 0u;
    GP4_GLOBAL(uint32_t, 0x00623e84) = 0u;
    GP4_GLOBAL(uint32_t, 0x00623e88) = 0u;
    GP4_GLOBAL(uint32_t, 0x00623e8c) = 0u;
    GP4_GLOBAL(uint32_t, 0x00623e90) = 0u;
    GP4_GLOBAL(uint32_t, 0x00623e94) = 0u;
    GP4_GLOBAL(uint32_t, 0x00623e98) = 0u;
    uint8_t* records = cornerRecords();
    c.ebx = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(records));
    GP4_FIELD(uint32_t, records, 0x1f0) = 0u;
    GP4_FIELD(uint32_t, records, 0x4f0) = 0u;
    GP4_FIELD(uint32_t, records, 0x7f0) = 0u;
    GP4_FIELD(uint32_t, records, 0xaf0) = 0u;
    GP4_GLOBAL(uint32_t, 0x00603560) = 0u;
    GP4_GLOBAL(uint32_t, 0x00603564) = 0u;
    GP4_GLOBAL(uint32_t, 0x00603750) = 0u;

    const uint32_t step = GP4_GLOBAL(uint32_t, 0x006228ac);
    c.ebp = step;
    uint32_t remainder = 0;
    const uint32_t total = gp4::div64(static_cast<uint64_t>(span + (step >> 1)), step, &remainder);
    c.eax = total;
    c.edx = remainder;
    GP4_GLOBAL(uint32_t, 0x006228bc) = total;
    GP4_GLOBAL(uint32_t, 0x006228b8) = total;
    GP4_GLOBAL(uint32_t, 0x006228b4) = GP4_GLOBAL(uint32_t, 0x006228b0);
    loadSpan(c);

    if ((car[0x203] & 0x40u) != 0u) {
        gp4::call_regs(0x0041073d, c);
        car[0x203] &= 0xbfu;
        car[0x21c] |= 0x80u;
    }
    gp4::call_regs(0x00416708, c);
    gp4::call_regs(0x00416738, c);
    gp4::call_regs(0x0041325b, c);
    gp4::call_regs(0x00420a21, c);
    GP4_GLOBAL(uint8_t, 0x006228c0) = 0xffu;
    GP4_GLOBAL(uint32_t, 0x006228a8) = 0u;
    gp4::call_regs(0x0041d8ab, c);
    gp4::call_regs(0x00401fe0, c);
    gp4::call_regs(0x004157ec, c);
    gp4::call_regs(0x004168fd, c);

    for (;;) {
        gp4::call_regs(0x0041bee6, c);
        loadSpan(c);
        gp4::call_regs(0x0041658b, c);
        gp4::call_regs(0x004180b0, c);
        gp4::call_regs(0x0041a1a0, c);
        gp4::call_regs(0x0041a265, c);
        gp4::call_regs(0x00419b6f, c);
        gp4::call_regs(0x0041d5a1, c);
        gp4::call_regs(0x004195db, c);
        gp4::call_regs(0x00420bf9, c);
        gp4::call_regs(0x004131ed, c);
        gp4::call_regs(0x0041325b, c);
        c.eax = 0u - GP4_GLOBAL(uint32_t, 0x00623ebc);
        GP4_GLOBAL(uint32_t, 0x0063803c) = c.eax;
        gp4::call_regs(0x00416708, c);
        gp4::call_regs(0x00416738, c);
        if (GP4_GLOBAL(uint8_t, 0x006228c0) == 0xffu) {
            gp4::call_regs(0x004178e0, c);
        }
        gp4::call_regs(0x00419c10, c);
        gp4::call_regs(0x0042040b, c);
        gp4::call_regs(0x004197ec, c);
        gp4::call_regs(0x0041a01a, c);
        gp4::call_regs(0x0041d8ab, c);
        gp4::call_regs(0x00401fe0, c);
        gp4::call_regs(0x004157ec, c);
        gp4::call_regs(0x004168fd, c);
        gp4::call_regs(0x00416b58, c);
        gp4::call_regs(0x0041c31e, c);
        gp4::call_regs(0x00419891, c);

        GP4_GLOBAL(uint32_t, 0x006228a8) = GP4_GLOBAL(uint32_t, 0x006228a8) + 1u;
        GP4_FIELD(uint32_t, car, 0xc) = GP4_GLOBAL(uint32_t, 0x00638030) + GP4_GLOBAL(uint32_t, 0x00638dd0);

        const uint32_t remaining = GP4_GLOBAL(uint32_t, 0x006228b8) - GP4_GLOBAL(uint32_t, 0x006228b4);
        c.eax = remaining;
        GP4_GLOBAL(uint32_t, 0x006228b8) = remaining;
        if (remaining == 0u) {
            break;
        }
        if (static_cast<int32_t>(remaining) > GP4_GLOBAL(int32_t, 0x006228b0)) {
            c.eax = GP4_GLOBAL(uint32_t, 0x006228b0);
        }
        GP4_GLOBAL(uint32_t, 0x006228b4) = c.eax;
        GP4_GLOBAL(uint8_t, 0x006228c0) = 0u;
    }

    gp4::call_regs(0x00420c87, c);
    gp4::call_regs(0x0041982f, c);
    gp4::call_regs(0x004198a1, c);
    if (GP4_GLOBAL(uint8_t, 0x00603700) != 0u) {
        finishReplay(c);
    } else {
        finishNormal(c);
    }
    GP4_GLOBAL(uint32_t, 0x0060384c) = span;

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->ebp = c.ebp;
    r->esi = c.esi;
    r->edi = c.edi;
    r->eflags = (r->eflags & ~0x8d5u) | (c.eflags & 0x8d5u);
}
GP4_IMPL(0x004198c7, FUN_004198c7, "regs(esi:ptr[0x420]:layout=car_00420d3f+car_00420a21+rec_004105c7+car_00402db6+rec_0041325b+car_004168fd+rec_0041b950+car_0041aea9+rec_004132e5+rec_00412b88+rec_00419220+car_00416ec9+rec_004178e0+car_00420d3f+rates_0041073d+car_004198c7, edi:rec[0x8943a0,0x160,0..25]) -> (eax, ebx, ecx, edx, ebp, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_00405489+state_004105c7+integ_004200a7+engine_00413606+ring_008943a0+bank_004279ab+state_0041062a+tune_004057cf+state_00404ed0+state_00404f33+state_00404e9c+drive_004054e6+state_00416708+recs_006380d8+state_004208bd+state_004094e3+idle_00420a21+view_00609860+trig_00622e98+pos_0041ccd0+state_0041f489+state_0041b950+state_00411109+state_0041b600+frac_00624790+state_0041b7e2+state_00416fce+state_0041242f+state_0066d8c0+sums_0041a236+state_00416dec+state_0041a2ec+state_0041416e+state_00412b88+state_00419220+state_004193fa+state_0041931d+tyre_00601510+floor_00603498+state_00413397+wheel_004193fa+sel_0041b5b6+bits_004171b6+bits_004171f9+tyre_0041724d+state_00417415+gain_0062f880+state_00419afd+dw_00419d76+spin_0041f28d+wheel_004205a0+lim_00420e6b+state_0041f613+state_004209ae+state_0042027f+state_00420e1d+lim_00420bf9+state_004178e0+sums_00419f9e+curves_0062ecb0+dw_0041c027+state_0041bce9+state_0041bd56+state_0041bbef+state_0041bd28+div_0041bc3a+wheel_006380d8+state_0041befb+state_0041c145+state_0041c228+state_0041a619+const_006258b8+aero_00637f38+bounds_0041970f+wheels_00420d3f+gain_0041b852+engine_004198c7+tyre_004198c7+steps_004198c7; maxinsn=64000000; wall=3600")
