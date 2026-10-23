#include <gp4/gp4.h>
#include <gp4/d3d8.h>

#pragma pack(push, 1)
struct Unknown_005cce40 {
    IDirect3DVertexBuffer8* VertexBuffer;
    uint8_t Unknown04[0x18];
    uint8_t Flag1c;
};
#pragma pack(pop)

// Locks the vertex buffer and writes `value` into the dword at +0xc of each of the first
// four 0x18-byte vertices, then unlocks it. The first stack argument is unused.
// FUNCTION: GP4 0x005cce40
void __fastcall FUN_005cce40(Unknown_005cce40* self, void* /*edx*/, int /*unused*/, int value) {
    if (self->Flag1c != 0 && self->VertexBuffer != nullptr) {
        uint8_t* data;
        self->VertexBuffer->Lock(0, 0, &data, 0);
        for (int i = 4; i != 0; --i) {
            *(int32_t*)(data + 0xc) = value;
            data += 0x18;
        }
        self->VertexBuffer->Unlock();
    }
}
GP4_IMPL(0x005cce40, FUN_005cce40, "thiscall(ptr[0x40]:{0:nptr[16]:com=IDirect3DVertexBuffer8, 0x1c:u8}, i32, i32) -> void; comfail=off")
