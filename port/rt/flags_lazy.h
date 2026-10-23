/* port/rt/flags_lazy.h - lazy arithmetic flags of the lifted C-shape (docs/LIFT_DESIGN.md sec. 3).
 *
 * Inside a lifted body flags are computed eagerly and only where live, mostly fused into C
 * relations (`cmp;jne` -> `if (a != b)`). At a boundary (C-shape exit, bridge, pushfd) the last
 * producer is left as a lazy record in the Cpu, QEMU-style:
 *
 *     c->cc_op   which formula (kind << 2 | width code)          CC_NONE: c->eflags holds the bits
 *     c->cc_a    first value of the record (see the table below)
 *     c->cc_b    second value
 *
 * and readers materialise only what they need: CC_CF(c), CC_ZF(c), gp4l_cond(c, GP4L_CC_L),
 * gp4l_eflags(c) (a pushfd image). The same formulas are available without a Cpu for eager
 * in-body use: gp4l_cc_compute(op, a, b) returns the six arithmetic bits of a record and
 * gp4l_cond_flags(f, cc) tests a condition on such bits.
 *
 * Fidelity. Every architecturally defined flag equals the CPU's (tests/native/test_lift_flags.cpp
 * checks this against pushfd and setcc on the host, for every producer below, 8/16/32 bits, all
 * 64 incoming arithmetic-flag states). Architecturally undefined flags follow the pinned Unicorn
 * 2.1.x (QEMU) model, which is include/gp4/flags.h's convention, so a lift and the original agree
 * in the oracle (tests/test_lift_flags.py runs the same vectors in Unicorn):
 *     and/or/xor/test  AF = 0
 *     shl/shr/sar/shld/shrd (count != 0)  AF = 0; OF = msb(result ^ cc_b) for every count;
 *                      8/16-bit shl/shr with count >= width: CF from the pre-shift value
 *     rol/ror          OF = the count-1 formula for every count != 0
 *     rcl/rcr          OF = msb(operand ^ result) for every effective count != 0
 *     mul/imul         ZF/SF/PF from the low half of the product, AF = 0
 * The formulas agree with include/gp4/flags.h (sub, add, logic, neg, inc, dec), which the test
 * also checks when compiled as C++.
 *
 * Record conventions (operands may carry garbage above the width; the materialiser masks):
 *
 *     kind   cc_a                     cc_b                            producers
 *     ADD    operand a                operand b                       add, xadd, adc with CF=0
 *     ADC    operand a                operand b (result a+b+1)        adc with CF=1
 *     SUB    operand a                operand b                       sub, cmp, neg (0,x), cmps,
 *                                                                     scas, cmpxchg, sbb with CF=0
 *     SBB    operand a                operand b (result a-b-1)        sbb with CF=1
 *     LOGIC  result                   (unused)                        and, or, xor, test
 *     INC    operand before           arith flags before (CF kept)    inc
 *     DEC    operand before           arith flags before (CF kept)    dec
 *     SHL    result                   operand << (count-1)            shl, sal, shld
 *     SHR    result                   operand >> (count-1)            shr, sar (arithmetic >>), shrd
 *     ROL    result                   arith flags before              rol
 *     ROR    result                   arith flags before              ror
 *     MUL    low half of the product  nonzero iff CF = OF = 1         mul, imul (all forms)
 *
 * Shift and rotate counts of zero leave the flags (and the record) untouched; the producer
 * helpers below handle that. rcl/rcr, sahf, stc/clc/cmc and popfd write the bits eagerly
 * (CC_NONE). Not modelled here: bt/bts/btr/btc, bsf/bsr, div/idiv, BCD - the lifter computes
 * their defined CF/ZF eagerly or uses the hardware helper of section 3 (div at 0x52107f).
 *
 * Float-free C for C and C++ (invariant I3). Note on names: wingdi.h also defines `CC_NONE 0`;
 * the definition below is token-identical, so including both is harmless.
 */
#ifndef GP4_PORT_RT_FLAGS_LAZY_H
#define GP4_PORT_RT_FLAGS_LAZY_H

#include "cpu.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- record kinds and cc_op values -------------------------------------------------------- */

#define GP4L_CCK_NONE  0u
#define GP4L_CCK_ADD   1u
#define GP4L_CCK_ADC   2u
#define GP4L_CCK_SUB   3u
#define GP4L_CCK_SBB   4u
#define GP4L_CCK_LOGIC 5u
#define GP4L_CCK_INC   6u
#define GP4L_CCK_DEC   7u
#define GP4L_CCK_SHL   8u
#define GP4L_CCK_SHR   9u
#define GP4L_CCK_ROL   10u
#define GP4L_CCK_ROR   11u
#define GP4L_CCK_MUL   12u

/* cc_op = kind << 2 | w, w = width code: 0 = 8-bit, 1 = 16-bit, 2 = 32-bit (3 is invalid).
 * So CC_<KIND>8 + w is the op of that kind at width code w. */
#define GP4L_CC_OP(kind, w) (((uint32_t)(kind) << 2) | (uint32_t)(w))
#define GP4L_CC_KIND(op)    ((uint32_t)(op) >> 2)
#define GP4L_CC_WCODE(op)   ((uint32_t)(op) & 3u)

#define CC_NONE 0
#define CC_ADD8    4
#define CC_ADD16   5
#define CC_ADD32   6
#define CC_ADC8    8
#define CC_ADC16   9
#define CC_ADC32   10
#define CC_SUB8    12
#define CC_SUB16   13
#define CC_SUB32   14
#define CC_SBB8    16
#define CC_SBB16   17
#define CC_SBB32   18
#define CC_LOGIC8  20
#define CC_LOGIC16 21
#define CC_LOGIC32 22
#define CC_INC8    24
#define CC_INC16   25
#define CC_INC32   26
#define CC_DEC8    28
#define CC_DEC16   29
#define CC_DEC32   30
#define CC_SHL8    32
#define CC_SHL16   33
#define CC_SHL32   34
#define CC_SHR8    36
#define CC_SHR16   37
#define CC_SHR32   38
#define CC_ROL8    40
#define CC_ROL16   41
#define CC_ROL32   42
#define CC_ROR8    44
#define CC_ROR16   45
#define CC_ROR32   46
#define CC_MUL8    48
#define CC_MUL16   49
#define CC_MUL32   50
#define GP4L_CC_LIMIT 52   /* every valid op is below this */

GP4L_STATIC_CHECK(cc_add32, CC_ADD32 == GP4L_CC_OP(GP4L_CCK_ADD, 2));
GP4L_STATIC_CHECK(cc_sub32, CC_SUB32 == GP4L_CC_OP(GP4L_CCK_SUB, 2));
GP4L_STATIC_CHECK(cc_shr32, CC_SHR32 == GP4L_CC_OP(GP4L_CCK_SHR, 2));
GP4L_STATIC_CHECK(cc_mul32, CC_MUL32 == GP4L_CC_OP(GP4L_CCK_MUL, 2));

/* Width helpers for a width code w. */
#define GP4L_W_BITS(w) (8u << (w))
#define GP4L_W_MASK(w) (0xffffffffu >> (32u - (8u << (w))))
#define GP4L_W_SIGN(w) (1u << ((8u << (w)) - 1u))

/* x86 condition codes: the low nibble of jcc (0x70+cc, 0x0f 0x80+cc), setcc (0x0f 0x90+cc) and
 * cmovcc (0x0f 0x40+cc). Odd codes are the negation of the even code below them. */
#define GP4L_CC_O  0u    /* OF                 */
#define GP4L_CC_NO 1u
#define GP4L_CC_B  2u    /* CF        (c, nae) */
#define GP4L_CC_AE 3u    /*           (nc, nb) */
#define GP4L_CC_E  4u    /* ZF        (z)      */
#define GP4L_CC_NE 5u    /*           (nz)     */
#define GP4L_CC_BE 6u    /* CF | ZF   (na)     */
#define GP4L_CC_A  7u    /*           (nbe)    */
#define GP4L_CC_S  8u    /* SF                 */
#define GP4L_CC_NS 9u
#define GP4L_CC_P  10u   /* PF        (pe)     */
#define GP4L_CC_NP 11u   /*           (po)     */
#define GP4L_CC_L  12u   /* SF != OF  (nge)    */
#define GP4L_CC_GE 13u   /*           (nl)     */
#define GP4L_CC_LE 14u   /* ZF | SF != OF (ng) */
#define GP4L_CC_G  15u   /*           (nle)    */

/* ---- pure formulas ------------------------------------------------------------------------- */

/* PF of the low byte of v: set when it has an even number of 1 bits. */
GP4L_INLINE uint32_t gp4l_parity(uint32_t v)
{
    v ^= v >> 4;                                  /* fold the low byte's two nibbles */
    return ((0x9669u >> (v & 0xfu)) & 1u) << 2;   /* 0x9669: bit n set iff n has even parity */
}

/* ZF | SF | PF of a result r already masked to its width; s is the width's sign bit. */
GP4L_INLINE uint32_t gp4l_szp(uint32_t r, uint32_t s)
{
    return (r == 0u ? GP4L_ZF : 0u) | ((r & s) ? GP4L_SF : 0u) | gp4l_parity(r);
}

/* Sign-extend the low (8 << w) bits of v (two's complement, no implementation-defined casts). */
GP4L_INLINE uint32_t gp4l_sx(uint32_t w, uint32_t v)
{
    return ((v & GP4L_W_MASK(w)) ^ GP4L_W_SIGN(w)) - GP4L_W_SIGN(w);
}

GP4L_INLINE int gp4l_cc_valid(uint32_t op)
{
    return op < GP4L_CC_LIMIT && (op == CC_NONE || ((op & 3u) != 3u && (op >> 2) != 0u));
}

/* The six arithmetic EFLAGS bits of the record (op, a, b); op must not be CC_NONE. */
GP4L_INLINE uint32_t gp4l_cc_compute(uint32_t op, uint32_t a, uint32_t b)
{
    const uint32_t w = op & 3u, m = GP4L_W_MASK(w), s = GP4L_W_SIGN(w);
    const uint32_t keep = GP4L_PF | GP4L_AF | GP4L_ZF | GP4L_SF;   /* rotates leave these */
    uint32_t r, f;
    switch (op >> 2) {
    case GP4L_CCK_ADD:
        a &= m; b &= m; r = (a + b) & m;
        f = r < a ? GP4L_CF : 0u;
        return f | gp4l_szp(r, s) | ((a ^ b ^ r) & GP4L_AF) | ((~(a ^ b) & (a ^ r) & s) ? GP4L_OF : 0u);
    case GP4L_CCK_ADC:
        a &= m; b &= m; r = (a + b + 1u) & m;
        f = r <= a ? GP4L_CF : 0u;                 /* carry out of a + b + 1 */
        return f | gp4l_szp(r, s) | ((a ^ b ^ r) & GP4L_AF) | ((~(a ^ b) & (a ^ r) & s) ? GP4L_OF : 0u);
    case GP4L_CCK_SUB:
        a &= m; b &= m; r = (a - b) & m;
        f = a < b ? GP4L_CF : 0u;
        return f | gp4l_szp(r, s) | ((a ^ b ^ r) & GP4L_AF) | (((a ^ b) & (a ^ r) & s) ? GP4L_OF : 0u);
    case GP4L_CCK_SBB:
        a &= m; b &= m; r = (a - b - 1u) & m;
        f = a <= b ? GP4L_CF : 0u;                 /* borrow out of a - b - 1 */
        return f | gp4l_szp(r, s) | ((a ^ b ^ r) & GP4L_AF) | (((a ^ b) & (a ^ r) & s) ? GP4L_OF : 0u);
    case GP4L_CCK_LOGIC:
        return gp4l_szp(a & m, s);                 /* CF = OF = 0, AF = 0 (undefined) */
    case GP4L_CCK_INC:
        a &= m; r = (a + 1u) & m;
        return (b & GP4L_CF) | gp4l_szp(r, s) | ((a ^ r) & GP4L_AF) | (r == s ? GP4L_OF : 0u);
    case GP4L_CCK_DEC:
        a &= m; r = (a - 1u) & m;
        return (b & GP4L_CF) | gp4l_szp(r, s) | ((a ^ r) & GP4L_AF) | (a == s ? GP4L_OF : 0u);
    case GP4L_CCK_SHL:                             /* CF = msb of the operand one step before */
        a &= m;
        return ((b & s) ? GP4L_CF : 0u) | gp4l_szp(a, s) | (((a ^ b) & s) ? GP4L_OF : 0u);
    case GP4L_CCK_SHR:                             /* CF = lsb of the operand one step before */
        a &= m;
        return (b & GP4L_CF) | gp4l_szp(a, s) | (((a ^ b) & s) ? GP4L_OF : 0u);
    case GP4L_CCK_ROL:                             /* CF = lsb(result), OF = msb ^ CF */
        a &= m; f = a & GP4L_CF;
        return (b & keep) | f | ((((a & s) ? 1u : 0u) ^ f) ? GP4L_OF : 0u);
    case GP4L_CCK_ROR:                             /* CF = msb(result), OF = msb ^ next bit */
        a &= m;
        return (b & keep) | ((a & s) ? GP4L_CF : 0u) | (((a ^ (a << 1)) & s) ? GP4L_OF : 0u);
    case GP4L_CCK_MUL:
        return gp4l_szp(a & m, s) | (b ? (GP4L_CF | GP4L_OF) : 0u);
    default:
        return 0u;
    }
}

/* Condition cc (GP4L_CC_*) on arithmetic flag bits f. */
GP4L_INLINE int gp4l_cond_flags(uint32_t f, uint32_t cc)
{
    uint32_t r;
    switch ((cc >> 1) & 7u) {
    case 0:  r = f >> 11; break;                              /* O  */
    case 1:  r = f; break;                                    /* B  */
    case 2:  r = f >> 6; break;                               /* E  */
    case 3:  r = f | (f >> 6); break;                         /* BE */
    case 4:  r = f >> 7; break;                               /* S  */
    case 5:  r = f >> 2; break;                               /* P  */
    case 6:  r = (f >> 7) ^ (f >> 11); break;                 /* L  */
    default: r = ((f >> 7) ^ (f >> 11)) | (f >> 6); break;    /* LE */
    }
    return (int)((r ^ cc) & 1u);
}

/* Replace the six arithmetic bits of eflags with those of arith. */
GP4L_INLINE uint32_t gp4l_merge(uint32_t eflags, uint32_t arith)
{
    return (eflags & ~GP4L_ARITH) | (arith & GP4L_ARITH);
}

/* ---- the record in a Cpu --------------------------------------------------------------------- */

GP4L_INLINE void gp4l_cc_set(Cpu* c, uint32_t op, uint32_t a, uint32_t b)
{
    c->cc_op = op;
    c->cc_a = a;
    c->cc_b = b;
}
/* Emitter form; `c` is the lifted function's Cpu* parameter. */
#define CC_SET(op, a, b) gp4l_cc_set(c, (uint32_t)(op), (uint32_t)(a), (uint32_t)(b))

/* The six arithmetic bits currently in effect. */
GP4L_INLINE uint32_t gp4l_arith(const Cpu* c)
{
    return c->cc_op == CC_NONE ? (c->eflags & GP4L_ARITH) : gp4l_cc_compute(c->cc_op, c->cc_a, c->cc_b);
}

/* Full EFLAGS as pushfd would push it: arithmetic bits from the record, DF from c->df, every
 * other bit from c->eflags. */
GP4L_INLINE uint32_t gp4l_eflags(const Cpu* c)
{
    return (c->eflags & ~(GP4L_ARITH | GP4L_DF)) | gp4l_arith(c) | (c->df ? GP4L_DF : 0u);
}

/* Record for a producer that keeps some incoming flags (INC, DEC, ROL, ROR): cc_b = flags before. */
GP4L_INLINE void gp4l_cc_set_keep(Cpu* c, uint32_t op, uint32_t a)
{
    const uint32_t before = gp4l_arith(c);
    gp4l_cc_set(c, op, a, before);
}

/* Materialise the record into c->eflags (CC_NONE afterwards). */
GP4L_INLINE void gp4l_cc_flush(Cpu* c)
{
    c->eflags = gp4l_merge(c->eflags, gp4l_arith(c));
    c->cc_op = CC_NONE;
}

/* popfd / a bridge capturing the native EFLAGS: everything, including DF. */
GP4L_INLINE void gp4l_set_eflags(Cpu* c, uint32_t v)
{
    c->eflags = v;
    c->df = (v >> 10) & 1u;
    c->cc_op = CC_NONE;
}

/* Set the six arithmetic bits eagerly, keeping every other bit. */
GP4L_INLINE void gp4l_set_arith(Cpu* c, uint32_t arith)
{
    c->eflags = gp4l_merge(c->eflags, arith);
    c->cc_op = CC_NONE;
}

/* ---- consumers -------------------------------------------------------------------------- */

/* CF (0/1), with the common producers decided straight from the record. */
GP4L_INLINE uint32_t gp4l_cf(const Cpu* c)
{
    const uint32_t op = c->cc_op, m = GP4L_W_MASK(op & 3u);
    switch (op >> 2) {
    case GP4L_CCK_NONE:  return c->eflags & GP4L_CF;
    case GP4L_CCK_ADD:   return ((c->cc_a + c->cc_b) & m) < (c->cc_a & m) ? 1u : 0u;
    case GP4L_CCK_SUB:   return (c->cc_a & m) < (c->cc_b & m) ? 1u : 0u;
    case GP4L_CCK_LOGIC: return 0u;
    case GP4L_CCK_INC:
    case GP4L_CCK_DEC:   return c->cc_b & GP4L_CF;
    default:             return gp4l_cc_compute(op, c->cc_a, c->cc_b) & GP4L_CF;
    }
}

/* ZF (0/1), likewise. */
GP4L_INLINE uint32_t gp4l_zf(const Cpu* c)
{
    const uint32_t op = c->cc_op, m = GP4L_W_MASK(op & 3u);
    switch (op >> 2) {
    case GP4L_CCK_NONE:  return (c->eflags >> 6) & 1u;
    case GP4L_CCK_ADD:   return ((c->cc_a + c->cc_b) & m) == 0u ? 1u : 0u;
    case GP4L_CCK_SUB:   return ((c->cc_a ^ c->cc_b) & m) == 0u ? 1u : 0u;
    case GP4L_CCK_LOGIC: return (c->cc_a & m) == 0u ? 1u : 0u;
    default:             return (gp4l_cc_compute(op, c->cc_a, c->cc_b) >> 6) & 1u;
    }
}

#define CC_CF(c) ((int)gp4l_cf(c))
#define CC_PF(c) ((int)((gp4l_arith(c) >> 2) & 1u))
#define CC_AF(c) ((int)((gp4l_arith(c) >> 4) & 1u))
#define CC_ZF(c) ((int)gp4l_zf(c))
#define CC_SF(c) ((int)((gp4l_arith(c) >> 7) & 1u))
#define CC_OF(c) ((int)((gp4l_arith(c) >> 11) & 1u))

/* Condition cc (GP4L_CC_*) of the flags in effect: jcc / setcc / cmovcc after a boundary.
 * cmp/sub/neg and and/or/xor/test records are decided from the operands, like QEMU does. */
GP4L_INLINE int gp4l_cond(const Cpu* c, uint32_t cc)
{
    const uint32_t op = c->cc_op, w = op & 3u, m = GP4L_W_MASK(w), s = GP4L_W_SIGN(w);
    uint32_t r;
    if ((op >> 2) == GP4L_CCK_SUB) {
        const uint32_t a = c->cc_a & m, b = c->cc_b & m;
        switch ((cc >> 1) & 7u) {
        case 1:  r = a < b; break;                                              /* B  */
        case 2:  r = a == b; break;                                             /* E  */
        case 3:  r = a <= b; break;                                             /* BE */
        case 6:  r = (int32_t)gp4l_sx(w, a) < (int32_t)gp4l_sx(w, b); break;    /* L  */
        case 7:  r = (int32_t)gp4l_sx(w, a) <= (int32_t)gp4l_sx(w, b); break;   /* LE */
        default: return gp4l_cond_flags(gp4l_cc_compute(op, a, b), cc);
        }
        return (int)((r ^ cc) & 1u);
    }
    if ((op >> 2) == GP4L_CCK_LOGIC) {                    /* CF = OF = 0 */
        const uint32_t v = c->cc_a & m;
        switch ((cc >> 1) & 7u) {
        case 0:
        case 1:  r = 0u; break;                                                 /* O, B */
        case 2:
        case 3:  r = v == 0u; break;                                            /* E, BE */
        case 4:
        case 6:  r = (v & s) != 0u; break;                                      /* S, L */
        case 7:  r = v == 0u || (v & s) != 0u; break;                           /* LE */
        default: r = gp4l_parity(v) >> 2; break;                                /* P */
        }
        return (int)((r ^ cc) & 1u);
    }
    return gp4l_cond_flags(gp4l_arith(c), cc);
}
#define CC_COND(c, cc) gp4l_cond((c), (cc))

/* ---- producers: compute the result, leave the record ------------------------------------
 * Every helper takes the operands as the full guest registers or memory values, w the width
 * code (0/1/2; per-width macros follow), and returns the result masked to the width; the caller
 * merges an 8/16-bit result into its register. The plain add/sub/cmp/logic records are one
 * CC_SET each and need no helper; these exist for the producers whose record or result needs
 * care (carry-in, kept flags, counts, products). */

GP4L_INLINE uint32_t gp4l_add_w(Cpu* c, uint32_t w, uint32_t a, uint32_t b)
{
    gp4l_cc_set(c, GP4L_CC_OP(GP4L_CCK_ADD, w), a, b);
    return (a + b) & GP4L_W_MASK(w);
}

GP4L_INLINE uint32_t gp4l_sub_w(Cpu* c, uint32_t w, uint32_t a, uint32_t b)   /* also cmp */
{
    gp4l_cc_set(c, GP4L_CC_OP(GP4L_CCK_SUB, w), a, b);
    return (a - b) & GP4L_W_MASK(w);
}

GP4L_INLINE uint32_t gp4l_logic_w(Cpu* c, uint32_t w, uint32_t r)   /* r = a & b, a | b, a ^ b */
{
    gp4l_cc_set(c, GP4L_CC_OP(GP4L_CCK_LOGIC, w), r, 0u);
    return r & GP4L_W_MASK(w);
}

GP4L_INLINE uint32_t gp4l_adc_w(Cpu* c, uint32_t w, uint32_t a, uint32_t b)
{
    const uint32_t cin = gp4l_cf(c);
    gp4l_cc_set(c, GP4L_CC_OP(cin ? GP4L_CCK_ADC : GP4L_CCK_ADD, w), a, b);
    return (a + b + cin) & GP4L_W_MASK(w);
}

GP4L_INLINE uint32_t gp4l_sbb_w(Cpu* c, uint32_t w, uint32_t a, uint32_t b)
{
    const uint32_t cin = gp4l_cf(c);
    gp4l_cc_set(c, GP4L_CC_OP(cin ? GP4L_CCK_SBB : GP4L_CCK_SUB, w), a, b);
    return (a - b - cin) & GP4L_W_MASK(w);
}

GP4L_INLINE uint32_t gp4l_neg_w(Cpu* c, uint32_t w, uint32_t a)
{
    gp4l_cc_set(c, GP4L_CC_OP(GP4L_CCK_SUB, w), 0u, a);
    return (0u - a) & GP4L_W_MASK(w);
}

GP4L_INLINE uint32_t gp4l_inc_w(Cpu* c, uint32_t w, uint32_t a)
{
    gp4l_cc_set_keep(c, GP4L_CC_OP(GP4L_CCK_INC, w), a);
    return (a + 1u) & GP4L_W_MASK(w);
}

GP4L_INLINE uint32_t gp4l_dec_w(Cpu* c, uint32_t w, uint32_t a)
{
    gp4l_cc_set_keep(c, GP4L_CC_OP(GP4L_CCK_DEC, w), a);
    return (a - 1u) & GP4L_W_MASK(w);
}

/* Shifts: the count is masked to 5 bits at every width (an 8-bit shl by 9 gives 0); a masked
 * count of 0 changes nothing. n is the full count operand (cl or the immediate). */
GP4L_INLINE uint32_t gp4l_shl_w(Cpu* c, uint32_t w, uint32_t v, uint32_t n)
{
    const uint32_t m = GP4L_W_MASK(w);
    uint32_t t;
    n &= 31u;
    v &= m;
    if (n == 0u) return v;
    t = v << (n - 1u);                         /* each C shift stays below 32 */
    gp4l_cc_set(c, GP4L_CC_OP(GP4L_CCK_SHL, w), (t << 1) & m, t);
    return (t << 1) & m;
}

GP4L_INLINE uint32_t gp4l_shr_w(Cpu* c, uint32_t w, uint32_t v, uint32_t n)
{
    uint32_t t;
    n &= 31u;
    v &= GP4L_W_MASK(w);
    if (n == 0u) return v;
    t = v >> (n - 1u);
    gp4l_cc_set(c, GP4L_CC_OP(GP4L_CCK_SHR, w), t >> 1, t);
    return t >> 1;
}

/* Signed >> is arithmetic on every compiler this targets (MSVC, clang, gcc). */
GP4L_INLINE uint32_t gp4l_sar_w(Cpu* c, uint32_t w, uint32_t v, uint32_t n)
{
    const uint32_t m = GP4L_W_MASK(w);
    uint32_t t, r;
    n &= 31u;
    if (n == 0u) return v & m;
    t = (uint32_t)((int32_t)gp4l_sx(w, v) >> (n - 1u));
    r = (uint32_t)((int32_t)t >> 1) & m;
    gp4l_cc_set(c, GP4L_CC_OP(GP4L_CCK_SHR, w), r, t);
    return r;
}

/* Rotates: the 5-bit masked count decides whether flags change; the rotation itself is by the
 * masked count modulo the width (rol al, 8 leaves al but sets CF = its lsb). */
GP4L_INLINE uint32_t gp4l_rol_w(Cpu* c, uint32_t w, uint32_t v, uint32_t n)
{
    const uint32_t bits = GP4L_W_BITS(w), m = GP4L_W_MASK(w);
    uint32_t k, r;
    n &= 31u;
    v &= m;
    if (n == 0u) return v;
    k = n & (bits - 1u);
    r = k ? ((v << k) | (v >> (bits - k))) & m : v;
    gp4l_cc_set_keep(c, GP4L_CC_OP(GP4L_CCK_ROL, w), r);
    return r;
}

GP4L_INLINE uint32_t gp4l_ror_w(Cpu* c, uint32_t w, uint32_t v, uint32_t n)
{
    const uint32_t bits = GP4L_W_BITS(w), m = GP4L_W_MASK(w);
    uint32_t k, r;
    n &= 31u;
    v &= m;
    if (n == 0u) return v;
    k = n & (bits - 1u);
    r = k ? ((v >> k) | (v << (bits - k))) & m : v;
    gp4l_cc_set_keep(c, GP4L_CC_OP(GP4L_CCK_ROR, w), r);
    return r;
}

/* Rotates through CF rotate width+1 bits: the masked count is reduced mod 9 (8-bit) or 17
 * (16-bit); an effective count of 0 changes nothing. Written eagerly (CC_NONE afterwards). */
GP4L_INLINE uint32_t gp4l_rcl_w(Cpu* c, uint32_t w, uint32_t v, uint32_t n)
{
    const uint32_t bits = GP4L_W_BITS(w), m = GP4L_W_MASK(w), s = GP4L_W_SIGN(w);
    uint32_t f, cf, r;
    n &= 31u;
    if (w == 0u) n %= 9u; else if (w == 1u) n %= 17u;
    v &= m;
    if (n == 0u) return v;
    f = gp4l_arith(c);
    r = (v << n) | ((f & GP4L_CF) << (n - 1u));
    if (n > 1u) r |= v >> (bits + 1u - n);
    r &= m;
    cf = (v >> (bits - n)) & 1u;               /* the last bit rotated out of the top */
    gp4l_set_arith(c, (f & ~(GP4L_CF | GP4L_OF)) | cf | (((v ^ r) & s) ? GP4L_OF : 0u));
    return r;
}

GP4L_INLINE uint32_t gp4l_rcr_w(Cpu* c, uint32_t w, uint32_t v, uint32_t n)
{
    const uint32_t bits = GP4L_W_BITS(w), m = GP4L_W_MASK(w), s = GP4L_W_SIGN(w);
    uint32_t f, cf, r;
    n &= 31u;
    if (w == 0u) n %= 9u; else if (w == 1u) n %= 17u;
    v &= m;
    if (n == 0u) return v;
    f = gp4l_arith(c);
    r = (v >> n) | ((f & GP4L_CF) << (bits - n));
    if (n > 1u) r |= v << (bits + 1u - n);
    r &= m;
    cf = (v >> (n - 1u)) & 1u;                 /* the last bit rotated out of the bottom */
    gp4l_set_arith(c, (f & ~(GP4L_CF | GP4L_OF)) | cf | (((v ^ r) & s) ? GP4L_OF : 0u));
    return r;
}

/* Double-precision shifts (32-bit only in GP4): shld d, src, n / shrd d, src, n. */
GP4L_INLINE uint32_t gp4l_shld32(Cpu* c, uint32_t d, uint32_t src, uint32_t n)
{
    uint32_t t, r;
    n &= 31u;
    if (n == 0u) return d;
    t = n == 1u ? d : (d << (n - 1u)) | (src >> (33u - n));
    r = (d << n) | (src >> (32u - n));
    gp4l_cc_set(c, CC_SHL32, r, t);
    return r;
}

GP4L_INLINE uint32_t gp4l_shrd32(Cpu* c, uint32_t d, uint32_t src, uint32_t n)
{
    uint32_t t, r;
    n &= 31u;
    if (n == 0u) return d;
    t = n == 1u ? d : (d >> (n - 1u)) | (src << (33u - n));
    r = (d >> n) | (src << (32u - n));
    gp4l_cc_set(c, CC_SHR32, r, t);
    return r;
}

/* Multiplies. One-operand forms return the low half (AX for the 8-bit forms, which write AX
 * whole) and store the high half through *hi; imul_2 is the two/three-operand imul r, r/m(, imm). */
GP4L_INLINE uint32_t gp4l_mul8(Cpu* c, uint32_t al, uint32_t src)          /* -> AX */
{
    const uint32_t p = (al & 0xffu) * (src & 0xffu);
    gp4l_cc_set(c, CC_MUL8, p, p >> 8);
    return p;
}

GP4L_INLINE uint32_t gp4l_imul8(Cpu* c, uint32_t al, uint32_t src)         /* -> AX */
{
    const uint32_t p = (uint32_t)((int32_t)gp4l_sx(0u, al) * (int32_t)gp4l_sx(0u, src));
    gp4l_cc_set(c, CC_MUL8, p, p - gp4l_sx(0u, p));
    return p & 0xffffu;
}

GP4L_INLINE uint32_t gp4l_mul16(Cpu* c, uint32_t ax, uint32_t src, uint32_t* dx)
{
    const uint32_t p = (ax & 0xffffu) * (src & 0xffffu);
    *dx = p >> 16;
    gp4l_cc_set(c, CC_MUL16, p, p >> 16);
    return p & 0xffffu;
}

GP4L_INLINE uint32_t gp4l_imul16(Cpu* c, uint32_t ax, uint32_t src, uint32_t* dx)
{
    const uint32_t p = (uint32_t)((int32_t)gp4l_sx(1u, ax) * (int32_t)gp4l_sx(1u, src));
    *dx = p >> 16;
    gp4l_cc_set(c, CC_MUL16, p, p - gp4l_sx(1u, p));
    return p & 0xffffu;
}

GP4L_INLINE uint32_t gp4l_mul32(Cpu* c, uint32_t eax, uint32_t src, uint32_t* edx)
{
    const uint64_t p = (uint64_t)eax * src;
    *edx = (uint32_t)(p >> 32);
    gp4l_cc_set(c, CC_MUL32, (uint32_t)p, *edx);
    return (uint32_t)p;
}

GP4L_INLINE uint32_t gp4l_imul32(Cpu* c, uint32_t eax, uint32_t src, uint32_t* edx)
{
    const uint64_t p = (uint64_t)((int64_t)(int32_t)eax * (int64_t)(int32_t)src);
    const uint32_t lo = (uint32_t)p, hi = (uint32_t)(p >> 32);
    *edx = hi;
    gp4l_cc_set(c, CC_MUL32, lo, hi - ((lo & 0x80000000u) ? 0xffffffffu : 0u));
    return lo;
}

GP4L_INLINE uint32_t gp4l_imul16_2(Cpu* c, uint32_t a, uint32_t b)
{
    const uint32_t p = (uint32_t)((int32_t)gp4l_sx(1u, a) * (int32_t)gp4l_sx(1u, b));
    gp4l_cc_set(c, CC_MUL16, p, p - gp4l_sx(1u, p));
    return p & 0xffffu;
}

GP4L_INLINE uint32_t gp4l_imul32_2(Cpu* c, uint32_t a, uint32_t b)
{
    uint32_t hi;
    return gp4l_imul32(c, a, b, &hi);
}

/* Flag-only instructions. */
GP4L_INLINE void gp4l_stc(Cpu* c) { gp4l_set_arith(c, gp4l_arith(c) | GP4L_CF); }
GP4L_INLINE void gp4l_clc(Cpu* c) { gp4l_set_arith(c, gp4l_arith(c) & ~GP4L_CF); }
GP4L_INLINE void gp4l_cmc(Cpu* c) { gp4l_set_arith(c, gp4l_arith(c) ^ GP4L_CF); }
GP4L_INLINE void gp4l_std(Cpu* c) { c->df = 1u; }
GP4L_INLINE void gp4l_cld(Cpu* c) { c->df = 0u; }

/* sahf: SF ZF AF PF CF from AH (pass the byte); OF is kept. */
GP4L_INLINE void gp4l_sahf(Cpu* c, uint32_t ah)
{
    const uint32_t take = GP4L_SF | GP4L_ZF | GP4L_AF | GP4L_PF | GP4L_CF;
    gp4l_set_arith(c, (gp4l_arith(c) & GP4L_OF) | (ah & take));
}

/* lahf: the byte for AH (SF ZF 0 AF 0 PF 1 CF). */
GP4L_INLINE uint32_t gp4l_lahf(const Cpu* c)
{
    return (gp4l_arith(c) & (GP4L_SF | GP4L_ZF | GP4L_AF | GP4L_PF | GP4L_CF)) | 0x02u;
}

/* Per-width spellings for the emitter. */
#define gp4l_add8(c, a, b)   gp4l_add_w((c), 0u, (a), (b))
#define gp4l_add16(c, a, b)  gp4l_add_w((c), 1u, (a), (b))
#define gp4l_add32(c, a, b)  gp4l_add_w((c), 2u, (a), (b))
#define gp4l_sub8(c, a, b)   gp4l_sub_w((c), 0u, (a), (b))
#define gp4l_sub16(c, a, b)  gp4l_sub_w((c), 1u, (a), (b))
#define gp4l_sub32(c, a, b)  gp4l_sub_w((c), 2u, (a), (b))
#define gp4l_logic8(c, r)    gp4l_logic_w((c), 0u, (r))
#define gp4l_logic16(c, r)   gp4l_logic_w((c), 1u, (r))
#define gp4l_logic32(c, r)   gp4l_logic_w((c), 2u, (r))
#define gp4l_adc8(c, a, b)   gp4l_adc_w((c), 0u, (a), (b))
#define gp4l_adc16(c, a, b)  gp4l_adc_w((c), 1u, (a), (b))
#define gp4l_adc32(c, a, b)  gp4l_adc_w((c), 2u, (a), (b))
#define gp4l_sbb8(c, a, b)   gp4l_sbb_w((c), 0u, (a), (b))
#define gp4l_sbb16(c, a, b)  gp4l_sbb_w((c), 1u, (a), (b))
#define gp4l_sbb32(c, a, b)  gp4l_sbb_w((c), 2u, (a), (b))
#define gp4l_neg8(c, a)      gp4l_neg_w((c), 0u, (a))
#define gp4l_neg16(c, a)     gp4l_neg_w((c), 1u, (a))
#define gp4l_neg32(c, a)     gp4l_neg_w((c), 2u, (a))
#define gp4l_inc8(c, a)      gp4l_inc_w((c), 0u, (a))
#define gp4l_inc16(c, a)     gp4l_inc_w((c), 1u, (a))
#define gp4l_inc32(c, a)     gp4l_inc_w((c), 2u, (a))
#define gp4l_dec8(c, a)      gp4l_dec_w((c), 0u, (a))
#define gp4l_dec16(c, a)     gp4l_dec_w((c), 1u, (a))
#define gp4l_dec32(c, a)     gp4l_dec_w((c), 2u, (a))
#define gp4l_shl8(c, v, n)   gp4l_shl_w((c), 0u, (v), (n))
#define gp4l_shl16(c, v, n)  gp4l_shl_w((c), 1u, (v), (n))
#define gp4l_shl32(c, v, n)  gp4l_shl_w((c), 2u, (v), (n))
#define gp4l_shr8(c, v, n)   gp4l_shr_w((c), 0u, (v), (n))
#define gp4l_shr16(c, v, n)  gp4l_shr_w((c), 1u, (v), (n))
#define gp4l_shr32(c, v, n)  gp4l_shr_w((c), 2u, (v), (n))
#define gp4l_sar8(c, v, n)   gp4l_sar_w((c), 0u, (v), (n))
#define gp4l_sar16(c, v, n)  gp4l_sar_w((c), 1u, (v), (n))
#define gp4l_sar32(c, v, n)  gp4l_sar_w((c), 2u, (v), (n))
#define gp4l_rol8(c, v, n)   gp4l_rol_w((c), 0u, (v), (n))
#define gp4l_rol16(c, v, n)  gp4l_rol_w((c), 1u, (v), (n))
#define gp4l_rol32(c, v, n)  gp4l_rol_w((c), 2u, (v), (n))
#define gp4l_ror8(c, v, n)   gp4l_ror_w((c), 0u, (v), (n))
#define gp4l_ror16(c, v, n)  gp4l_ror_w((c), 1u, (v), (n))
#define gp4l_ror32(c, v, n)  gp4l_ror_w((c), 2u, (v), (n))
#define gp4l_rcl8(c, v, n)   gp4l_rcl_w((c), 0u, (v), (n))
#define gp4l_rcl16(c, v, n)  gp4l_rcl_w((c), 1u, (v), (n))
#define gp4l_rcl32(c, v, n)  gp4l_rcl_w((c), 2u, (v), (n))
#define gp4l_rcr8(c, v, n)   gp4l_rcr_w((c), 0u, (v), (n))
#define gp4l_rcr16(c, v, n)  gp4l_rcr_w((c), 1u, (v), (n))
#define gp4l_rcr32(c, v, n)  gp4l_rcr_w((c), 2u, (v), (n))

#ifdef __cplusplus
}  /* extern "C" */
#endif

#endif /* GP4_PORT_RT_FLAGS_LAZY_H */
