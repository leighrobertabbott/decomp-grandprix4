// lead v3 -> v4: forward=300:30 - each real c4 Sim_Tick state is also run forward 10 s by the original, the
// per-car entries taken every 30th tick (forward-simulated states add coverage only); derive=12000 holds them all
#include <gp4/gp4.h>
#include <gp4/flags.h>

namespace {

// Fields of the car record esi and of the track segment record edi, read through the live
// registers (callees hand esi/edi back).
inline uint8_t& U8(const gp4::Regs& c, uint32_t off) { return GP4_FIELD(uint8_t, c.esi, off); }
inline uint16_t& U16(const gp4::Regs& c, uint32_t off) { return GP4_FIELD(uint16_t, c.esi, off); }
inline uint32_t& U32(const gp4::Regs& c, uint32_t off) { return GP4_FIELD(uint32_t, c.esi, off); }
inline uint8_t& S8(const gp4::Regs& c, uint32_t off) { return GP4_FIELD(uint8_t, c.edi, off); }
inline uint16_t& S16(const gp4::Regs& c, uint32_t off) { return GP4_FIELD(uint16_t, c.edi, off); }

inline void Flags(gp4::Regs& c, uint32_t arith) { c.eflags = gp4::flags::merge(c.eflags, arith); }
inline void SetAx(gp4::Regs& c, uint32_t ax) { c.eax = (c.eax & 0xffff0000u) | (ax & 0xffffu); }
inline void SetAl(gp4::Regs& c, uint32_t al) { c.eax = (c.eax & 0xffffff00u) | (al & 0xffu); }
inline uint32_t Sx16(uint16_t v) { return static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(v))); }

// and/or/test byte [esi+off], imm
inline void AndB(gp4::Regs& c, uint32_t off, uint8_t mask) {
    uint8_t& b = U8(c, off);
    b = static_cast<uint8_t>(b & mask);
    Flags(c, gp4::flags::logic8(b));
}
inline void OrB(gp4::Regs& c, uint32_t off, uint8_t mask) {
    uint8_t& b = U8(c, off);
    b = static_cast<uint8_t>(b | mask);
    Flags(c, gp4::flags::logic8(b));
}
inline bool TestB(gp4::Regs& c, uint32_t off, uint8_t mask) {
    const uint32_t v = U8(c, off) & mask;
    Flags(c, gp4::flags::logic8(v));
    return v != 0u;
}

// One-operand imul (edx:eax = eax * src) as the oracle models it: CF = OF = the high dword is not
// the sign extension of the low one, ZF/SF/PF from the low dword, AF = 0.
inline void Imul(gp4::Regs& c, uint32_t src) {
    const int64_t p = static_cast<int64_t>(static_cast<int32_t>(c.eax)) * static_cast<int32_t>(src);
    c.eax = static_cast<uint32_t>(static_cast<uint64_t>(p));
    c.edx = static_cast<uint32_t>(static_cast<uint64_t>(p) >> 32);
    const uint32_t carry = (c.edx != static_cast<uint32_t>(static_cast<int32_t>(c.eax) >> 31)) ? 1u : 0u;
    Flags(c, gp4::flags::logic32(c.eax) | (carry ? (gp4::flags::CF | gp4::flags::OF) : 0u));
}

// Pit-lane bit 1 of +0x9c: set when bit 7 of +0x71 is set and 0x42c0c4 returns CF, else cleared.
inline void PitBit(gp4::Regs& c) {
    bool set = false;
    if (TestB(c, 0x71, 0x80)) {
        gp4::call_regs(0x0042c0c4, c);
        set = (c.eflags & gp4::CF) != 0u;
    }
    if (set) {
        OrB(c, 0x9c, 2);
    } else {
        AndB(c, 0x9c, 0xfd);
    }
}

}  // namespace

// FUNCTION: GP4 0x00435b61
// Per-car step for the car record esi (called by Sim_Step 0x4362cd for every car whose +0x414
// bit 6 is set; edi = the car's segment pointer +0x1c): resets the per-frame flag bytes, then
// either the +0x7a bit 7/6 path (0x409467, 0x418ecf) or the full update - the +0xe5 bit 0 branch
// (0x4314be ... 0x406dbb, 0x40f794/0x4349dc) or the other branch (0x427a53, 0x415d1c/0x415ef6,
// 0x426b30, 0x4035c3 on the clamped +0x96 term, 0x428fd3.. when word +0x9a >= 4, 0x402db6) -
// followed by the common tail; finally +0x21c bit 7 mirrors bit 6 and 0x431fd7 runs. Registers
// and flags are what the original leaves (the callees' results, threaded through every call).
void __cdecl FUN_00435b61(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.edi = U32(c, 0x1c);
    GP4_GLOBAL(uint32_t, 0x00603d24) = c.edi;
    c.eax = Sx16(U16(c, 0x180));
    GP4_GLOBAL(uint32_t, 0x0060355c) = c.eax;
    U16(c, 0x10c) = U16(c, 0x9c);
    U16(c, 0x9c) = 0;
    U8(c, 0x86) = 0;
    U8(c, 0x76) = 0;
    AndB(c, 0x8f, 0x7f);
    AndB(c, 0x8f, 0xbf);
    AndB(c, 0x8f, 0xdf);
    AndB(c, 0x8f, 0xef);

    const uint32_t lane = S8(c, 0x1b) & 0x20u;
    Flags(c, gp4::flags::logic8(lane));
    if (lane != 0u) {
        OrB(c, 0x8d, 2);
        OrB(c, 0x71, 0x80);
        AndB(c, 0x231, 0xdf);
        const uint32_t kind = S8(c, 0x48) & 3u;
        SetAl(c, kind);
        Flags(c, gp4::flags::logic8(kind));
        if (kind == 0u) {
            OrB(c, 0x9c, 0x10);
        } else {
            Flags(c, gp4::flags::sub8(kind, 3u));
        }
    } else {
        AndB(c, 0x8d, 0xfd);
    }
    AndB(c, 0x26b, 0xfb);
    AndB(c, 0x232, 0xfd);
    AndB(c, 0x21c, 0xbf);
    gp4::call_regs(0x004320f2, c);

    if (!TestB(c, 0x1ce, 0x10)) {
        c.eax = Sx16(U16(c, 0x9a));
        const uint32_t limit = GP4_GLOBAL(uint32_t, 0x0062fb94);
        Flags(c, gp4::flags::sub32(c.eax, limit));
        if (static_cast<int32_t>(c.eax) >= static_cast<int32_t>(limit)) {
            OrB(c, 0x1ce, 0x10);
        }
    }
    if (TestB(c, 0xe5, 4)) {
        OrB(c, 0xca, 4);
    }
    gp4::call_regs(0x0043227e, c);

    SetAl(c, GP4_GLOBAL(uint8_t, 0x0066d8bf));
    U8(c, 0x236) = static_cast<uint8_t>(c.eax);
    c.eax = U32(c, 0x40);
    U32(c, 0x44) = c.eax;
    U16(c, 0xec) = U16(c, 0xe);
    {
        const uint32_t a = S16(c, 0x60);
        SetAx(c, a - 0x100u);
        Flags(c, gp4::flags::sub16(a, 0x100u));
        U16(c, 0x11c) = static_cast<uint16_t>(c.eax);
        const uint32_t b = S16(c, 0x62);
        SetAx(c, b - 0x100u);
        Flags(c, gp4::flags::sub16(b, 0x100u));
        U16(c, 0x11e) = static_cast<uint16_t>(c.eax);
    }
    Flags(c, gp4::flags::logic16(U16(c, 0x90)));
    if (static_cast<int16_t>(U16(c, 0x90)) < 0) {
        SetAx(c, U16(c, 0x11c));
    }
    U16(c, 0xb0) = static_cast<uint16_t>(c.eax);

    if (TestB(c, 0xce, 0x80)) {
        TestB(c, 0xe5, 4);
        const uint32_t laps = U8(c, 0x70);
        Flags(c, gp4::flags::sub8(laps, 1u));
        if (static_cast<int8_t>(laps) >= 1) {
            const uint32_t dx = S16(c, 0x1a) & 0x7ffu;
            c.edx = (c.edx & 0xffff0000u) | dx;
            const uint32_t gate = GP4_GLOBAL(uint16_t, 0x0062d254);
            Flags(c, gp4::flags::sub16(dx, gate));
            if (static_cast<int16_t>(dx) >= static_cast<int16_t>(gate)) {
                AndB(c, 0xce, 0x7f);
            }
        }
    }

    bool retired = TestB(c, 0x7a, 0x80);
    if (!retired) {
        retired = TestB(c, 0x7a, 0x40);
    }
    if (retired) {
        gp4::call_regs(0x00409467, c);
        gp4::call_regs(0x00418ecf, c);
    } else {
        gp4::call_regs(0x0041f1c1, c);
        c.eax = U32(c, 0x240);
        gp4::call_regs(0x004354e7, c);
        U16(c, 0xba) = static_cast<uint16_t>(c.eax);

        if (TestB(c, 0xe5, 1)) {
            gp4::call_regs(0x004314be, c);
            GP4_GLOBAL(uint8_t, 0x00603c35) = 0xffu;
            gp4::call_regs(0x00434667, c);
            if (TestB(c, 0xfe, 4) && TestB(c, 0x230, 0x80) && !TestB(c, 0x8d, 2)) {
                AndB(c, 0xfe, 0xfb);
            }
            gp4::call_regs(0x0043259c, c);
            gp4::call_regs(0x00405893, c);
            gp4::call_regs(0x00405489, c);
            gp4::call_regs(0x00429c7f, c);
            gp4::call_regs(0x004289d0, c);

            if (TestB(c, 0xce, 0x40)) {
                bool clear;
                const uint32_t count = U8(c, 0x1f7);
                Flags(c, gp4::flags::sub8(count, 0u));
                if (count == 0u) {
                    clear = true;
                } else {
                    const uint32_t left = (count - 1u) & 0xffu;
                    U8(c, 0x1f7) = static_cast<uint8_t>(left);
                    Flags(c, (gp4::flags::sub8(count, 1u) & ~gp4::flags::CF) | (c.eflags & gp4::flags::CF));
                    if (left == 0u) {
                        clear = true;
                    } else {
                        uint32_t ax = U16(c, 0x90);
                        SetAx(c, ax);
                        Flags(c, gp4::flags::logic16(ax));
                        if (static_cast<int16_t>(ax) < 0) {
                            Flags(c, gp4::flags::neg16(ax));
                            ax = (0u - ax) & 0xffffu;
                            SetAx(c, ax);
                        }
                        Flags(c, gp4::flags::add16(ax, 0x200u));
                        ax = (ax + 0x200u) & 0xffffu;
                        SetAx(c, ax);
                        const uint32_t speed = U16(c, 0xb0);
                        Flags(c, gp4::flags::sub16(ax, speed));
                        clear = static_cast<int16_t>(ax) < static_cast<int16_t>(speed);
                    }
                }
                if (clear) {
                    AndB(c, 0xce, 0xbf);
                    U8(c, 0x1f7) = 0;
                }
            }

            PitBit(c);
            if (TestB(c, 0xe5, 4)) {
                gp4::call_regs(0x00428fd3, c);
            } else {
                U16(c, 0xb4) = 0;
                if (TestB(c, 0xca, 4)) {
                    SetAx(c, 0x1ffu);
                    U16(c, 0x174) = 0x1ffu;
                    gp4::call_regs(0x004298e4, c);
                }
            }
            gp4::call_regs(0x004266dc, c);
            gp4::call_regs(0x00418138, c);
            GP4_GLOBAL(uint8_t, 0x00627945) = 0xffu;
            GP4_GLOBAL(uint8_t, 0x00627944) = 0u;
            GP4_GLOBAL(uint8_t, 0x00627947) = 0u;
            c.edi = U32(c, 0x1c);
            c.eax = U32(c, 0);
            c.edx = U32(c, 4);
            gp4::call_regs(0x00406dbb, c);
            U32(c, 0x1c) = c.edi;
            const uint32_t onTrack = GP4_GLOBAL(uint8_t, 0x00627946);
            Flags(c, gp4::flags::sub8(onTrack, 0u));
            if (onTrack != 0u) {
                OrB(c, 0x1ce, 1);
            } else {
                AndB(c, 0x1ce, 0xfe);
            }
            gp4::call_regs(0x00407811, c);
            GP4_GLOBAL(uint32_t, 0x006278c4) = c.eax;
            gp4::call_regs(0x004322a6, c);
            gp4::call_regs(0x0043569a, c);
            gp4::call_regs(0x00409349, c);
            gp4::call_regs(0x00409416, c);
            gp4::call_regs(0x00438548, c);
            gp4::call_regs(0x004036ca, c);
            c.eax = Sx16(U16(c, 0x9a));
            const uint32_t before = c.eax;
            gp4::call_regs(0x0040489c, c);
            const uint32_t now = U16(c, 0x9a);
            c.edx = before;
            Flags(c, gp4::flags::sub16(now, before));
            SetAx(c, now - before);
            U16(c, 0xda) = static_cast<uint16_t>(c.eax);
            c.eax = U32(c, 0x98);
            Imul(c, GP4_GLOBAL(uint32_t, 0x00603854));
            U16(c, 0xde) = static_cast<uint16_t>(c.edx);
            gp4::call_regs(0x00427760, c);
            gp4::call_regs(0x004442c6, c);
            gp4::call_regs(0x004351c2, c);

            bool steer = true;   // false: 0x40f794
            const uint32_t ai = GP4_GLOBAL(uint8_t, 0x00638d1c);
            Flags(c, gp4::flags::logic8(ai));
            if (ai != 0u) {
                if (TestB(c, 0x8d, 2)) {
                    steer = false;
                } else if (!TestB(c, 0x71, 0x40)) {
                    steer = false;
                }
            }
            if (steer) {
                PitBit(c);
                gp4::call_regs(0x004349dc, c);
            } else {
                gp4::call_regs(0x0040f794, c);
            }
        } else {
            GP4_GLOBAL(uint8_t, 0x00603c35) = 0u;
            gp4::call_regs(0x00434667, c);
            gp4::call_regs(0x0043259c, c);
            gp4::call_regs(0x00432c4d, c);
            if (TestB(c, 0xfe, 8) && !TestB(c, 0x230, 0x10)) {
                gp4::call_regs(0x0042783c, c);
            }
            c.eax = U32(c, 0);
            GP4_GLOBAL(uint32_t, 0x00603d28) = c.eax;
            c.eax = U32(c, 4);
            GP4_GLOBAL(uint32_t, 0x00603d2c) = c.eax;
            {
                const uint32_t pos = U16(c, 0x18);
                SetAx(c, pos);
                GP4_GLOBAL(uint16_t, 0x00603d6a) = static_cast<uint16_t>(pos);
                const uint32_t ref = U16(c, 0x142);
                Flags(c, gp4::flags::sub16(pos, ref));
                SetAx(c, pos - ref);
                GP4_GLOBAL(uint16_t, 0x00603d6c) = static_cast<uint16_t>(c.eax);
            }
            c.eax = U16(c, 0xee);
            GP4_GLOBAL(uint32_t, 0x00603d3c) = c.eax;
            c.eax = U32(c, 0x98);
            GP4_GLOBAL(uint32_t, 0x00603d38) = c.eax;
            c.eax = Sx16(U16(c, 0xda));
            GP4_GLOBAL(uint32_t, 0x00603d34) = c.eax;
            SetAl(c, U8(c, 0x72));
            U8(c, 0x121) = static_cast<uint8_t>(c.eax);
            gp4::call_regs(0x00427a53, c);
            U16(c, 0xa0) = 0x4000u;
            c.eax = U16(c, 0x62);
            GP4_GLOBAL(uint32_t, 0x00603a48) = c.eax;
            gp4::call_regs(0x00415d1c, c);
            gp4::call_regs(0x00415ef6, c);
            if ((c.eflags & gp4::CF) != 0u) {
                const uint32_t was = U8(c, 0x121);
                SetAl(c, was);
                const uint32_t gear = U8(c, 0x72);
                Flags(c, gp4::flags::sub8(was, gear));
                if (was > gear) {
                    gp4::call_regs(0x00401462, c);
                    c.eax &= 0xffu;
                    Flags(c, gp4::flags::logic32(c.eax));
                    c.eax &= 1u;
                    Flags(c, gp4::flags::logic32(c.eax));
                    if (c.eax == 0u) {
                        OrB(c, 0x86, 0x80);
                    }
                }
                c.eax = GP4_GLOBAL(uint32_t, 0x00602fc0);
                U16(c, 0x1ae) = static_cast<uint16_t>(c.eax);
            }
            Flags(c, gp4::flags::logic16(U16(c, 0x1ae)));
            if (U16(c, 0x1ae) != 0u) {
                c.edx = GP4_GLOBAL(uint32_t, 0x00603854);
                gp4::call_regs(0x0041ae6c, c);
            }
            gp4::call_regs(0x00426b30, c);

            c.eax = Sx16(U16(c, 0x9a)) << 8;
            if (TestB(c, 0x71, 4)) {
                Flags(c, gp4::flags::neg32(c.eax));
                c.eax = 0u - c.eax;
            }
            U32(c, 0x39c) = c.eax;
            U32(c, 0x3a0) = c.eax;
            U32(c, 0x3a4) = c.eax;
            U32(c, 0x3a8) = c.eax;
            gp4::call_regs(0x00435854, c);
            gp4::call_regs(0x00427140, c);

            {
                const int32_t lean = static_cast<int32_t>((Sx16(U16(c, 0x96)) - 0x400u) << 14);
                c.ecx = U16(c, 0x146);
                Flags(c, gp4::flags::sub32(c.ecx, 0x10u));
                if (static_cast<int32_t>(c.ecx) < 0x10) {
                    c.ecx = 0x10u;
                }
                int32_t rem;
                c.eax = static_cast<uint32_t>(gp4::idiv64(static_cast<int64_t>(lean), static_cast<int32_t>(c.ecx), &rem));
                c.edx = static_cast<uint32_t>(rem);
                c.eax += 0x4000u;
                Flags(c, gp4::flags::logic32(c.eax));
                if (static_cast<int32_t>(c.eax) < 0) {
                    Flags(c, gp4::flags::neg32(c.eax));
                    c.eax = 0u - c.eax;
                    Flags(c, gp4::flags::sub32(c.eax, 0x6000u));
                    if (c.eax >= 0x6000u) {
                        c.eax = 0x6000u;
                    }
                    Flags(c, gp4::flags::neg32(c.eax));
                    c.eax = 0u - c.eax;
                } else {
                    Flags(c, gp4::flags::sub32(c.eax, 0x6000u));
                    if (c.eax >= 0x6000u) {
                        c.eax = 0x6000u;
                    }
                }
                U16(c, 0x66) = static_cast<uint16_t>(c.eax);
            }
            gp4::call_regs(0x004322a6, c);
            gp4::call_regs(0x00409416, c);
            gp4::call_regs(0x00427760, c);
            gp4::call_regs(0x0043569a, c);
            c.eax = Sx16(U16(c, 0x66));
            gp4::call_regs(0x004035c3, c);
            U16(c, 0x90) = static_cast<uint16_t>(c.eax);

            const uint32_t gearNow = U16(c, 0x9a);
            Flags(c, gp4::flags::sub16(gearNow, 4u));
            if (static_cast<int16_t>(gearNow) < 4) {
                AndB(c, 0xe5, 0x7f);
                AndB(c, 0xe5, 0xbf);
                AndB(c, 0xe5, 0xdf);
                U32(c, 0xac) = 0u;
                U32(c, 0x288) = 0u;
            } else {
                gp4::call_regs(0x00428fd3, c);
                gp4::call_regs(0x00405893, c);
                gp4::call_regs(0x00405489, c);
                gp4::call_regs(0x004053ff, c);
                gp4::call_regs(0x00405254, c);
                gp4::call_regs(0x00435a4e, c);
                gp4::call_regs(0x00418756, c);
                gp4::call_regs(0x0042882e, c);
            }
            gp4::call_regs(0x00426ff4, c);
            gp4::call_regs(0x004036ca, c);
            gp4::call_regs(0x00402db6, c);
            U32(c, 8) = c.edx;
            U16(c, 0x12) = static_cast<uint16_t>(c.eax);
            U16(c, 0x16) = static_cast<uint16_t>(c.ebp);
            gp4::call_regs(0x0040304d, c);
            gp4::call_regs(0x00418d9a, c);
            gp4::call_regs(0x00444284, c);
            if (TestB(c, 0x9c, 0x10)) {
                OrB(c, 0x9c, 2);
                OrB(c, 0x1ce, 1);
            } else {
                AndB(c, 0x9c, 0xfd);
                AndB(c, 0x1ce, 0xfe);
            }
            gp4::call_regs(0x004350f1, c);
            gp4::call_regs(0x0043552d, c);
        }

        // 0x436127: common tail.
        gp4::call_regs(0x00433709, c);
        gp4::call_regs(0x0041ee1f, c);
        gp4::call_regs(0x00435aa4, c);
        gp4::call_regs(0x00435945, c);
        if (TestB(c, 0x237, 0xff)) {
            gp4::call_regs(0x004163a7, c);
        }
        if (!TestB(c, 0x7b, 2) && TestB(c, 0xce, 1)) {
            c.eax = U16(c, 0x62);
            Flags(c, gp4::flags::sub32(c.eax, 0xc8u));
            if (static_cast<int32_t>(c.eax) <= 0xc8) {
                AndB(c, 0xce, 0xfe);
            }
        }
        gp4::call_regs(0x00426fa5, c);
        gp4::call_regs(0x004289d0, c);

        {
            const uint32_t sector = S16(c, 0x1a) & 0x7ffu;
            Flags(c, gp4::flags::logic16(sector));
            const uint32_t side = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(U8(c, 0x67)))) & 0xffffu;
            // mov cx, ..; and cx, 0x7ff; mov al, ..; cbw; xchg cx, ax
            c.ecx = (c.ecx & 0xffff0000u) | side;
            SetAx(c, sector);
        }
        AndB(c, 0x21d, 0xfb);
        if (TestB(c, 0x8d, 2)) {
            OrB(c, 0x21d, 4);
            gp4::call_regs(0x00405985, c);
            const uint32_t ax = c.eax & 0xffffu;
            const uint32_t len = GP4_GLOBAL(uint16_t, 0x00868558);
            Flags(c, gp4::flags::sub16(ax, len));
            if (static_cast<int16_t>(ax) >= static_cast<int16_t>(len)) {
                Flags(c, gp4::flags::sub16(ax, len));
                SetAx(c, ax - len);
            }
        }
        {
            uint32_t ax = c.eax & 0xffffu;
            const uint32_t start = GP4_GLOBAL(uint16_t, 0x0066d88a);
            Flags(c, gp4::flags::sub16(ax, start));
            ax = (ax - start) & 0xffffu;
            if (static_cast<int16_t>(ax) < 0) {
                const uint32_t len = GP4_GLOBAL(uint16_t, 0x00868558);
                Flags(c, gp4::flags::add16(ax, len));
                ax = (ax + len) & 0xffffu;
            }
            const uint32_t len2 = GP4_GLOBAL(uint16_t, 0x00868558);
            Flags(c, gp4::flags::sub16(ax, len2));
            if (static_cast<int16_t>(ax) >= static_cast<int16_t>(len2)) {
                const uint32_t len3 = GP4_GLOBAL(uint16_t, 0x00868558);
                Flags(c, gp4::flags::sub16(ax, len3));
                ax = (ax - len3) & 0xffffu;
            }
            SetAx(c, ax);
            U16(c, 0x68) = static_cast<uint16_t>(ax);
            const uint32_t shifted = (ax << 6) & 0xffffu;
            const uint32_t cx = c.ecx & 0xffffu;
            Flags(c, gp4::flags::add16(shifted, cx));
            SetAx(c, shifted + cx);
            U16(c, 0xe2) = static_cast<uint16_t>(c.eax);
        }
        gp4::call_regs(0x0040db6c, c);
        c.eax = U32(c, 0x98);
        Imul(c, c.eax);
        U32(c, 0xd0) = c.edx;
        gp4::call_regs(0x00434e7d, c);
        gp4::call_regs(0x00440e25, c);
        gp4::call_regs(0x004442ef, c);
        if (TestB(c, 0x163, 0x80)) {
            gp4::call_regs(0x00434d98, c);
        }
        gp4::call_regs(0x00429dca, c);
        gp4::call_regs(0x0043c7d2, c);
        gp4::call_regs(0x0043576f, c);
        gp4::call_regs(0x00411247, c);
        gp4::call_regs(0x00411109, c);
        gp4::call_regs(0x00419070, c);
    }

    // 0x436230
    if (TestB(c, 0x21c, 0x40)) {
        OrB(c, 0x21c, 0x80);
    } else {
        AndB(c, 0x21c, 0x7f);
    }
    gp4::call_regs(0x00431fd7, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x00435b61, FUN_00435b61, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:rec[0x66fef0,0x41c,0..21]) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=carbg_0066fef0+cars_0066fef0+list_0066fe3c+search_0066d82c+lanes_0040da62+pend_0040daeb+state_004094e3+state_00403800+ring_008943a0+records_008943a0+words_008943a0+div_00403bb6+side_00601ba6+state_00431ffb+widths_00852c44+state_004059ef+rec_00433c4c+state_004320f2+state_00406b0a+ring_00406ac7+bounds_00406a57+ring_00405a12+links_00405a12+pit_00406dbb+segflag_004381ab+state_004381ab+trackgeo_008943a0+state_0040705f+frac_0040705f+state_00407af6+state_0040759e+trackfar_008943a0+surf_0041f02b+map_0040c43b+ring_0040c0ae+ptr_00603d24+walk_0041ee1f+state_0066d8c0+state_00431efb+state_00432f18+carx_0042fe2f+state_0043227e+pair_0042e8e6+gap_0043530b+carff_004314be+state_00405489+state_004053ff+state_00404ed0+state_00404f33+engine_00413606+tbl_00868598+gain_00403497+carf_004036ca+ringw_004291f4+pitw_00409467+state_0040e84e+state_0041e500+state_00411109+state_00411017+lap_0043b482+state_0041104f+state_00432330+state_0043c677+segw_0043c608+state_0041242f+state_0041b035+state_00418756+state_00418c68+state_00418d9a+state_0042595c+words_00413090+lanes_00429fcd+state_0043c1ba+scale_0066ec60+counter_0040f0dd+state_004154d5+flags_0042aa47+state_0040ee7b+state_00426091+cache_00426091+state_00425473+opt_00625a53+state_00426947+frac_00624790+state_0042882e+pit_00426fa5+ranges_004322a6+ring_004317ae+state_00427140+walk_00427f3c+state_00427d4b+state_00427880+state_00412af5+state_00435945+state_004295fe+ref_004298e4+tune_00428dc1+rng_0066d8c0+state_0043c4d9+gain_00428bea+seg_00428bea+ringw_00429c7f+look_00426320+rel_0042c0c4+state_00431fd7+rows_00434044+state_00432cc2+flag_00622454+state_004327cd+state_0043260e+state_00432a8b+state_00410894+state_004087aa+trk_007ad894+state_0040f112+div_0060138c+flags_00430449+rate_00603854+state_00433709+cars_00433709+segw_00441e25+state_00441c0c+seg_00441af6+lim_00434700+gate_004349dc+state_00434e7d+state_0040f629+flag_00604418+state_00437d47+state_0043247d+state_004125ce+flags_0066d909+state_0043c31b+state_0043c28a+circ_007adb50+tbl_0066d94c+gate_0043c7d2+state_004105c7+state_0041246e; derive=12000; forward=300:30")
