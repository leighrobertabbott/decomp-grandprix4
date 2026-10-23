#include <gp4/gp4.h>
#include <gp4/x87.h>

#pragma pack(push, 1)
struct Unknown_00453330_Cell {
    uint16_t* Tris00;    // triangle indices of this grid cell
    uint16_t Count04;    // number of entries in Tris00
};
struct Unknown_00453330_Tri {
    uint16_t Vert00[3];  // vertex indices into [0x9fb0c0]
    uint16_t Code06;     // surface code returned on a hit
    float A08;           // plane a*x + b*y + c*z + d = 0
    float B0C;
    float C10;
    float D14;
};
struct Unknown_00453330_Vert {
    float X00;
    float Y04;
    float Z08;
};
#pragma pack(pop)

static inline uint32_t bits_f32(float f) {
    union { float f; uint32_t u; } v;
    v.f = f;
    return v.u;
}

// Point query on the collision mesh: the (x, z) point picks a cell of the grid [0x9fb0a0]
// (origin 0x63ede4/0x63edf4, cell size 0x9fb0b4/0x9fb0b8, width 0x9fb0ac, height 0x9fb0b0);
// each triangle of the cell with a vertex below y whose edge signs enclose (x, z) copies its
// plane to 0x9fb084..0x9fb090. Without an out pointer the first such triangle's code is
// returned; with one, its plane height at (x, z) must not exceed y: the height is stored and
// the code returned. A miss stores y and returns -1.
// FUNCTION: GP4 0x00453330
int __cdecl FUN_00453330(float x, float y, float z, float* out) {
    using namespace gp4::x87;
    const Ext zero = ext_f32(GP4_GLOBAL(float, 0x005f0420));
    bool inside = true;

    Ext xr = ext_f32(x) - ext_f32(GP4_GLOBAL(float, 0x0063ede4));
    if ((fcom(xr, zero) & 0x0500u) == 0x0100u) {
        xr = ext_f32(GP4_GLOBAL(float, 0x005f0420));
        inside = false;
    }
    const Ext zt = ext_f32(z) - ext_f32(GP4_GLOBAL(float, 0x0063edf4));
    float zr = narrow_f32(zt);
    if ((fcom(zt, zero) & 0x0500u) == 0x0100u) {
        zr = 0.0f;
        inside = false;
    }

    gp4::Regs c = {};
    const double fx = gp4::cdecl_<0x005db88c, double>(narrow(xr / ext_f32(GP4_GLOBAL(float, 0x009fb0b4))));
    c.st_in = 1;
    set_in_st(c, 0, ext(fx));
    gp4::call_regs(0x005daabc, c);
    uint32_t col = c.eax;
    const double fz = gp4::cdecl_<0x005db88c, double>(narrow(ext_f32(zr) / ext_f32(GP4_GLOBAL(float, 0x009fb0b8))));
    gp4::Regs d = {};
    d.st_in = 1;
    set_in_st(d, 0, ext(fz));
    gp4::call_regs(0x005daabc, d);
    const uint32_t row = d.eax;

    const uint32_t width = GP4_GLOBAL(uint32_t, 0x009fb0ac);
    if (col >= width) {
        col = width - 1;
        inside = false;
    }
    if (row < GP4_GLOBAL(uint32_t, 0x009fb0b0) && inside) {
        const Unknown_00453330_Cell* cell = &GP4_GLOBAL(Unknown_00453330_Cell*, 0x009fb0a0)[width * row + col];
        uint32_t n = cell->Count04;
        const uint16_t* list = cell->Tris00;
        for (; n != 0; n--, list++) {
            const Unknown_00453330_Vert* verts = GP4_GLOBAL(Unknown_00453330_Vert*, 0x009fb0c0);
            const Unknown_00453330_Tri* t = &GP4_GLOBAL(Unknown_00453330_Tri*, 0x009fb0bc)[*list];
            const Unknown_00453330_Vert* p0 = &verts[t->Vert00[0]];
            if (!(p0->Y04 < y) && !(verts[t->Vert00[1]].Y04 < y) && !(verts[t->Vert00[2]].Y04 < y))
                continue;
            const Unknown_00453330_Vert* p1 = &verts[t->Vert00[1]];
            const Unknown_00453330_Vert* p2 = &verts[t->Vert00[2]];
            const Ext ex = ext_f32(x);
            const Ext ez = ext_f32(z);
            const Ext x0 = ext_f32(p0->X00), z0 = ext_f32(p0->Z08);
            const Ext x1 = ext_f32(p1->X00), z1 = ext_f32(p1->Z08);
            const Ext x2 = ext_f32(p2->X00), z2 = ext_f32(p2->Z08);
            const float e0 = narrow_f32(fchs(z1 - z0) * (x0 - ex) + (x1 - x0) * (z0 - ez));
            const float e1 = narrow_f32(fchs(z2 - z1) * (x1 - ex) + (x2 - x1) * (z1 - ez));
            const float e2 = narrow_f32(fchs(z0 - z2) * (x2 - ex) + (x0 - x2) * (z2 - ez));
            const uint32_t s0 = bits_f32(e0) & 0x80000000u;
            const uint32_t s1 = bits_f32(e1) & 0x80000000u;
            const uint32_t s2 = bits_f32(e2) & 0x80000000u;
            if ((((s1 ^ s2) | (s0 ^ s2)) ^ 0x80000000u) == 0u)
                continue;

            const Ext a = ext_f32(t->A08);
            const Ext cc = ext_f32(t->C10);
            const Ext dd = ext_f32(t->D14);
            const uint32_t b = *reinterpret_cast<const uint32_t*>(&t->B0C);
            GP4_GLOBAL(float, 0x009fb084) = narrow_f32(a);
            GP4_GLOBAL(uint32_t, 0x009fb088) = b;
            GP4_GLOBAL(float, 0x009fb08c) = narrow_f32(cc);
            GP4_GLOBAL(float, 0x009fb090) = narrow_f32(dd);
            if (out == nullptr)
                return t->Code06;
            Ext h;
            if (b == GP4_GLOBAL(uint32_t, 0x009fb2d0))
                h = ext_f32(p0->Y04);
            else
                h = (fchs(dd) - cc * ez - a * ex) / ext_f32(t->B0C);
            const uint32_t sw = fcom(h, ext_f32(y)) & 0x4100u;
            if (sw == 0x0100u || sw == 0x4000u) {
                *out = narrow_f32(h);
                const int code = t->Code06;
                if (code != -1)
                    return code;
                break;
            }
        }
    }
    if (out != nullptr)
        *reinterpret_cast<uint32_t*>(out) = bits_f32(y);
    return -1;
}
GP4_IMPL(0x00453330, FUN_00453330, "cdecl(f32[-41000..41000], f32[-100000..100000], f32[-41000..41000], nptr[4]) -> i32; globals=layout=mesh_00453330; gfields={0x009fb0bc:ptr[48]:{0*2/24:u16[0..2], 2*2/24:u16[0..2], 4*2/24:u16[0..2], 6*2/24:u16{2,4,8,0x10,0x20,7,0xffff}, 8*2/24:f32[-1..1], 0xc*2/24:u32{0x3f000000,0x3f400000,0x3f800000}, 0x10*2/24:f32[-1..1], 0x14*2/24:f32[-1000..1000]}, 0x009fb2d0:u32{=0x3f000000,0x3f800000,0}}")
