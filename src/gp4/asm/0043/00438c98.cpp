#include <gp4/gp4.h>
#include <gp4/x87.h>
#include <gp4/flags.h>

#pragma pack(push, 1)
// Collision-object record (0x78 bytes, the records 0x63bd7c + k*0x78 handed over by 0x0043ac7f).
struct Unknown_00438c98_Object {
    int32_t Pos[3];                 // +0x00 x/y/z position
    uint8_t Unknown0C[0x68 - 0x0c]; // +0x0c angles (read by 0x00402225), velocities, ...
    int32_t Unknown68;              // +0x68 radius (subtracted from the centre projection)
    uint8_t Unknown6C;
    uint8_t Shape6D;                // +0x6d index of the 0x5d8-byte shape block at 0x6099c0
};

// Shape block (0x5d8 bytes at 0x6099c0 + k*0x5d8): only its box is read here.
struct Unknown_00438c98_Shape {
    uint8_t Unknown00[0x20];
    int32_t Offset[3];              // +0x20 box centre offset in the object frame
    int32_t Extent[3];              // +0x2c box half extents
};
#pragma pack(pop)

typedef Unknown_00438c98_Object Object;
typedef Unknown_00438c98_Shape Shape;

static const uint32_t kBodyA = 0x00623038u;   // rotation body of the larger box
static const uint32_t kBodyB = 0x00623108u;   // rotation body of the other one

static inline Shape* shapeOf(const Object* o) {
    return reinterpret_cast<Shape*>(GP4_ARRAY(uint8_t, 0x006099c0) + static_cast<uint32_t>(o->Shape6D) * 0x5d8u);
}

// Signed maximum of the three half extents (ties keep the earlier one).
static inline int32_t boxMax(const Shape* s) {
    int32_t best = s->Extent[0];
    if (!(best >= s->Extent[1])) {
        best = s->Extent[1];
    }
    if (!(best >= s->Extent[2])) {
        best = s->Extent[2];
    }
    return best;
}

static inline uint32_t absValue(uint32_t v) {
    return (static_cast<int32_t>(v) < 0) ? 0u - v : v;
}

// fild the three dwords into body +0xb8/+0xc0/+0xc8, rotate them with 0x00401f02 and fistp the
// result +0xa0/+0xa8/+0xb0 into out[0..2].
static inline void rotateToWorld(gp4::Regs& c, uint32_t bodyAddr, int32_t x, int32_t y, int32_t z, int32_t* out) {
    uint8_t* body = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(bodyAddr));
    GP4_FIELD(double, body, 0xb8) = static_cast<double>(x);
    GP4_FIELD(double, body, 0xc0) = static_cast<double>(y);
    GP4_FIELD(double, body, 0xc8) = static_cast<double>(z);
    c.edx = bodyAddr;
    gp4::call_regs(0x00401f02, c);
    out[0] = gp4::x87::fistp32(GP4_FIELD(double, body, 0xa0));
    out[1] = gp4::x87::fistp32(GP4_FIELD(double, body, 0xa8));
    out[2] = gp4::x87::fistp32(GP4_FIELD(double, body, 0xb0));
}

// fild vec[0..2] into body +0xa0/+0xa8/+0xb0, rotate them back with 0x00401e2e (transpose) and
// fistp the result +0xb8/+0xc0/+0xc8 into vec[0..2].
static inline void rotateToLocal(gp4::Regs& c, uint32_t bodyAddr, int32_t* vec) {
    uint8_t* body = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(bodyAddr));
    GP4_FIELD(double, body, 0xa0) = static_cast<double>(vec[0]);
    GP4_FIELD(double, body, 0xa8) = static_cast<double>(vec[1]);
    GP4_FIELD(double, body, 0xb0) = static_cast<double>(vec[2]);
    c.edx = bodyAddr;
    gp4::call_regs(0x00401e2e, c);
    vec[0] = gp4::x87::fistp32(GP4_FIELD(double, body, 0xb8));
    vec[1] = gp4::x87::fistp32(GP4_FIELD(double, body, 0xc0));
    vec[2] = gp4::x87::fistp32(GP4_FIELD(double, body, 0xc8));
}

static inline void finish(gp4::Regs* r, uint32_t flags, bool contact) {
    r->eflags = gp4::flags::merge(r->eflags, (flags & ~1u) | (contact ? 1u : 0u));
}

// FUNCTION: GP4 0x00438c98
// Oriented-box contact test of the two collision objects esi and ebx (shape blocks 0x6099c0 +
// byte +0x6d * 0x5d8). The object whose box has the larger maximum half extent becomes the
// reference A ([0x607abc]; esi on a tie), the other B ([0x607ac0]). Both rotation bodies are
// built (0x00402225 into 0x623038 / 0x623108), the box centres rotated to world space and B's
// centre relative to A ([0x623e30..]) rotated into A's frame ([0x607a50..]). CF=0 (no contact)
// when |centre| - B's radius (+0x68) reaches A's half extent on x, z or y. Otherwise B's three
// half-extent axes are carried into A's frame ([0x607a5c], [0x607a68], [0x607a74]); CF=1 when
// B's centre is inside A's box. Else the 8 corners of B ([0x607ca0] x, [0x607ce0] y, [0x607d20] z)
// get Cohen-Sutherland outcodes against A's box ([0x607d60]): CF=0 when all share an outside bit,
// CF=1 when a corner is inside or one of the 12 edges clipped by 0x0043981a reaches the box.
// pushal/popal keep every register; the other flags are those of the last cmp/and/test (or of
// 0x0043981a) before the clc/stc.
void __cdecl FUN_00438c98(gp4::Regs* r) {
    Object* a = reinterpret_cast<Object*>(static_cast<uintptr_t>(r->esi));
    Object* b = reinterpret_cast<Object*>(static_cast<uintptr_t>(r->ebx));
    Shape* shapeA = shapeOf(a);
    Shape* shapeB = shapeOf(b);
    if (boxMax(shapeA) < boxMax(shapeB)) {
        Object* t = a;
        a = b;
        b = t;
        Shape* u = shapeA;
        shapeA = shapeB;
        shapeB = u;
    }
    GP4_GLOBAL(uint32_t, 0x00607abc) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(a));
    GP4_GLOBAL(uint32_t, 0x00607ac0) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(b));

    // A's box (maxima and minima) and B's half extents.
    GP4_GLOBAL(int32_t, 0x00607a2c) = shapeA->Extent[0];
    GP4_GLOBAL(uint32_t, 0x00607a38) = 0u - static_cast<uint32_t>(shapeA->Extent[0]);
    GP4_GLOBAL(int32_t, 0x00607a30) = shapeA->Extent[1];
    GP4_GLOBAL(uint32_t, 0x00607a3c) = 0u - static_cast<uint32_t>(shapeA->Extent[1]);
    GP4_GLOBAL(int32_t, 0x00607a34) = shapeA->Extent[2];
    GP4_GLOBAL(uint32_t, 0x00607a40) = 0u - static_cast<uint32_t>(shapeA->Extent[2]);
    GP4_GLOBAL(int32_t, 0x00607a44) = shapeB->Extent[0];
    GP4_GLOBAL(int32_t, 0x00607a48) = shapeB->Extent[1];
    GP4_GLOBAL(int32_t, 0x00607a4c) = shapeB->Extent[2];

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(a));
    c.ebx = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(b));
    c.edi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(shapeA));
    c.ecx = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(shapeB));
    c.edx = kBodyA;
    gp4::call_regs(0x00402225, c);
    c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(b));
    c.ebx = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(a));
    c.edx = kBodyB;
    gp4::call_regs(0x00402225, c);
    c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(a));
    c.ebx = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(b));

    // World-space box centre offsets.
    int32_t* offA = GP4_ARRAY(int32_t, 0x00607aa4);
    int32_t* offB = GP4_ARRAY(int32_t, 0x00607ab0);
    rotateToWorld(c, kBodyA, shapeA->Offset[0], shapeA->Offset[1], shapeA->Offset[2], offA);
    rotateToWorld(c, kBodyB, shapeB->Offset[0], shapeB->Offset[1], shapeB->Offset[2], offB);

    // B's box centre relative to A's, in world space, then in A's frame.
    int32_t* delta = GP4_ARRAY(int32_t, 0x00623e30);
    for (int i = 0; i < 3; ++i) {
        delta[i] = static_cast<int32_t>(static_cast<uint32_t>(b->Pos[i]) + static_cast<uint32_t>(offB[i])
            - static_cast<uint32_t>(a->Pos[i]) - static_cast<uint32_t>(offA[i]));
    }
    int32_t* centre = GP4_ARRAY(int32_t, 0x00607a50);
    uint8_t* bodyA = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(kBodyA));
    GP4_FIELD(double, bodyA, 0xa0) = static_cast<double>(delta[0]);
    GP4_FIELD(double, bodyA, 0xa8) = static_cast<double>(delta[1]);
    GP4_FIELD(double, bodyA, 0xb0) = static_cast<double>(delta[2]);
    c.edx = kBodyA;
    gp4::call_regs(0x00401e2e, c);
    centre[0] = gp4::x87::fistp32(GP4_FIELD(double, bodyA, 0xb8));
    centre[1] = gp4::x87::fistp32(GP4_FIELD(double, bodyA, 0xc0));
    centre[2] = gp4::x87::fistp32(GP4_FIELD(double, bodyA, 0xc8));

    // Separation of the centre beyond the radius on x, z, y: no contact.
    const uint32_t radius = static_cast<uint32_t>(b->Unknown68);
    static const int kAxisOrder[3] = {0, 2, 1};
    for (int k = 0; k < 3; ++k) {
        const int axis = kAxisOrder[k];
        const uint32_t reach = absValue(static_cast<uint32_t>(centre[axis])) - radius;
        const int32_t extent = GP4_ARRAY(int32_t, 0x00607a2c)[axis];
        if (static_cast<int32_t>(reach) >= extent) {
            finish(r, gp4::flags::sub32(reach, static_cast<uint32_t>(extent)), false);
            return;
        }
    }

    // B's half-extent axes in A's frame.
    int32_t* axisU = GP4_ARRAY(int32_t, 0x00607a5c);
    int32_t* axisV = GP4_ARRAY(int32_t, 0x00607a68);
    int32_t* axisW = GP4_ARRAY(int32_t, 0x00607a74);
    rotateToWorld(c, kBodyB, GP4_GLOBAL(int32_t, 0x00607a44), GP4_GLOBAL(int32_t, 0x00607a04), GP4_GLOBAL(int32_t, 0x00607a04), axisU);
    rotateToWorld(c, kBodyB, GP4_GLOBAL(int32_t, 0x00607a04), GP4_GLOBAL(int32_t, 0x00607a48), GP4_GLOBAL(int32_t, 0x00607a04), axisV);
    rotateToWorld(c, kBodyB, GP4_GLOBAL(int32_t, 0x00607a04), GP4_GLOBAL(int32_t, 0x00607a04), GP4_GLOBAL(int32_t, 0x00607a4c), axisW);
    rotateToLocal(c, kBodyA, axisU);
    rotateToLocal(c, kBodyA, axisV);
    rotateToLocal(c, kBodyA, axisW);

    // B's centre inside A's box: contact.
    {
        const int32_t* extent = GP4_ARRAY(int32_t, 0x00607a2c);
        uint32_t flags = 0;
        bool inside = true;
        for (int axis = 0; axis < 3; ++axis) {
            const uint32_t d = absValue(static_cast<uint32_t>(centre[axis]));
            flags = gp4::flags::sub32(d, static_cast<uint32_t>(extent[axis]));
            if (static_cast<int32_t>(d) >= extent[axis]) {
                inside = false;
                break;
            }
        }
        if (inside) {
            finish(r, flags, true);
            return;
        }
    }

    // The 8 corners of B's box and their outcodes against A's box.
    uint32_t* cornerX = GP4_ARRAY(uint32_t, 0x00607ca0);
    uint32_t* cornerY = GP4_ARRAY(uint32_t, 0x00607ce0);
    uint32_t* cornerZ = GP4_ARRAY(uint32_t, 0x00607d20);
    uint32_t* codes = GP4_ARRAY(uint32_t, 0x00607d60);
    uint32_t* corner[3] = {cornerX, cornerY, cornerZ};
    static const uint32_t kHighBit[3] = {1u, 2u, 4u};
    static const uint32_t kLowBit[3] = {8u, 0x10u, 0x20u};
    for (int k = 0; k < 8; ++k) {
        codes[k] = 0;
        for (int axis = 0; axis < 3; ++axis) {
            uint32_t v = static_cast<uint32_t>(centre[axis]);
            v = ((k & 1) != 0) ? v + static_cast<uint32_t>(axisU[axis]) : v - static_cast<uint32_t>(axisU[axis]);
            v = ((k & 4) != 0) ? v + static_cast<uint32_t>(axisV[axis]) : v - static_cast<uint32_t>(axisV[axis]);
            v = ((k & 2) != 0) ? v + static_cast<uint32_t>(axisW[axis]) : v - static_cast<uint32_t>(axisW[axis]);
            corner[axis][k] = v;
            if (static_cast<int32_t>(v) >= GP4_ARRAY(int32_t, 0x00607a2c)[axis]) {
                codes[k] |= kHighBit[axis];
            } else if (static_cast<int32_t>(v) <= GP4_ARRAY(int32_t, 0x00607a38)[axis]) {
                codes[k] |= kLowBit[axis];
            }
        }
    }

    // Every corner outside on a common side: no contact.
    uint32_t common = codes[0];
    for (int k = 1; k < 8; ++k) {
        common &= codes[k];
    }
    if (common != 0u) {
        finish(r, gp4::flags::logic32(common), false);
        return;
    }
    // A corner inside A's box: contact.
    for (int k = 0; k < 8; ++k) {
        if (codes[k] == 0u) {
            finish(r, gp4::flags::logic32(0u), true);
            return;
        }
    }
    // An edge of B crossing A's box: contact.
    c.eax = 0;
    for (uint32_t edge = 0; edge < 12u; ++edge) {
        c.ecx = edge;
        gp4::call_regs(0x0043981a, c);
        if ((c.eflags & 1u) != 0u) {
            finish(r, c.eflags, true);
            return;
        }
    }
    finish(r, gp4::flags::sub32(12u, 12u), false);
}
// Spec: object records as obj_0043ac7f (positions +-0x20000, shape index 0..21) except the radius
// +0x68, drawn 0..0x70000 - a bounding radius of the shape_006099c0 boxes (half extents up to
// 0x40000, half diagonal up to ~0x6ee00); with obj_0043ac7f's 0..0x2000 the "every corner on one
// side" exit (0x4397a0) never occurred in 1000 cases.
GP4_IMPL(0x00438c98, FUN_00438c98, "regs(ebx:ptr[0x78]:{*bytes, 0:i32[-0x20000..0x20000], 4:i32[-0x20000..0x20000], 8:i32[-0x20000..0x20000], 0x68:i32[0..0x70000], 0x6d:u8[0..21]}, esi:ptr[0x78]:{*bytes, 0:i32[-0x20000..0x20000], 4:i32[-0x20000..0x20000], 8:i32[-0x20000..0x20000], 0x68:i32[0..0x70000], 0x6d:u8[0..21]}) -> (cf, pf, af, zf, sf, of); cases=1000; globals=layout=shape_006099c0+clip_0043981a")
