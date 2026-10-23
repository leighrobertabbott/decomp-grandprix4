#include <gp4/gp4.h>
#include <gp4/x87.h>

#pragma pack(push, 1)
// 0x1c-byte record: a float at +0 (negated), two untouched floats and a quaternion (x, y, z, w).
struct Key_004e4150 {
    float X00;
    float Unknown04;
    float Unknown08;
    float Quat0c[4];
};
// 0x28-byte object (callers walk arrays of them with stride 0x28).
struct Unknown_004e4150 {
    int32_t Count00;              // rows of Table20
    int32_t Count04;              // records per row, also the vec3 count of Vec24
    uint8_t Unknown08[0x18];
    Key_004e4150** Table20;       // row pointers (at least 24)
    float* Vec24;                 // Count04 vec3s
};
#pragma pack(pop)

static inline void SwapRows(Unknown_004e4150* self, int a, int b) {
    Key_004e4150* t = self->Table20[a];
    self->Table20[a] = self->Table20[b];
    self->Table20[b] = t;
}

// Mirrors every record: swaps the quaternion's x/y and z/w, turns it into a matrix (D3DX
// 0x0055d0b3), scales elements 2, 6, 8, 9, 11, 14 by the constant at 0x005f06b0 and element 10 by
// its square, turns the matrix back into the quaternion (D3DX 0x0055d941) and negates the
// record's first float; then negates the first float of each vec3 at +0x24 and swaps the row
// pointers 6..10 with 11..15 and 16..19 with 20..23.
// FUNCTION: GP4 0x004e4150
void __fastcall FUN_004e4150(Unknown_004e4150* self) {
    using namespace gp4::x87;
    for (int32_t row = 0; row < self->Count00; row++) {
        for (int32_t j = 0; j < self->Count04; j++) {
            Key_004e4150* key = &self->Table20[row][j];
            float qx = key->Quat0c[0];
            float qz = key->Quat0c[2];
            float qw = key->Quat0c[3];
            key->Quat0c[0] = key->Quat0c[1];
            self->Table20[row][j].Quat0c[1] = qx;
            self->Table20[row][j].Quat0c[2] = qw;
            self->Table20[row][j].Quat0c[3] = qz;

            float m[16];
            gp4::stdcall_<0x0055d0b3, void*>(m, self->Table20[row][j].Quat0c);
            const float s = GP4_GLOBAL(float, 0x005f06b0);
            m[2] = m[2] * s;
            m[6] = m[6] * s;
            m[14] = m[14] * s;
            m[8] = m[8] * s;
            m[9] = m[9] * s;
            m[10] = narrow_f32(ext_f32(m[10]) * ext_f32(s) * ext_f32(s));
            m[11] = m[11] * s;
            gp4::stdcall_<0x0055d941, void*>(self->Table20[row][j].Quat0c, m);

            Key_004e4150* k2 = &self->Table20[row][j];
            k2->X00 = -k2->X00;
        }
    }
    for (int32_t i = 0; i < self->Count04; i++) {
        float* v = self->Vec24 + i * 3;
        *v = -*v;
    }
    SwapRows(self, 6, 11);
    SwapRows(self, 7, 12);
    SwapRows(self, 8, 13);
    SwapRows(self, 9, 14);
    SwapRows(self, 10, 15);
    SwapRows(self, 16, 20);
    SwapRows(self, 17, 21);
    SwapRows(self, 18, 22);
    SwapRows(self, 19, 23);
}
GP4_IMPL(0x004e4150, FUN_004e4150,
         "thiscall(ptr[0x30]:{0:i32{=0,0,1,24,-1}, 4:i32{=0,0,1,3,-1}, 0x20:ptr[0x60]:{0*24/4:ptr[0x60]:f32}, 0x24:ptr[0x30]:f32}) -> void")
