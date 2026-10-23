#include <gp4/gp4.h>

// The optional D3DX mesh the object wraps (vtable slots in D3DX8 ID3DXBaseMesh order; the methods are
// __stdcall with the object pushed as the first argument).
struct Unknown_00466410_Mesh {
    virtual int32_t __stdcall Slot00() = 0;
    virtual int32_t __stdcall Slot04() = 0;
    virtual int32_t __stdcall Slot08() = 0;
    virtual int32_t __stdcall Slot0c() = 0;
    virtual int32_t __stdcall Slot10() = 0;
    virtual int32_t __stdcall Slot14() = 0;
    virtual uint32_t __stdcall GetFVF() = 0;
    virtual int32_t __stdcall Slot1c() = 0;
    virtual int32_t __stdcall Slot20() = 0;
    virtual int32_t __stdcall Slot24() = 0;
    virtual int32_t __stdcall Slot28() = 0;
    virtual int32_t __stdcall Slot2c() = 0;
    virtual int32_t __stdcall GetVertexBuffer(void** ppVB) = 0;
    virtual int32_t __stdcall GetIndexBuffer(void** ppIB) = 0;
};

#pragma pack(push, 1)
struct Unknown_00466410 {
    uint8_t Unknown00[0xc];
    uint32_t Fvf0c;
    uint8_t Unknown10[0x120];
    Unknown_00466410_Mesh* Mesh130;
    uint8_t Unknown134[8];
    void* VertexBuffer13c;
    void* IndexBuffer140;
    uint32_t Value144;
};
#pragma pack(pop)

// Mesh buffer getter: with a D3DX mesh at +0x130 it returns the mesh's FVF in *fvfOut, -1 in *countOut and
// asks the mesh to fill the vertex-buffer and index-buffer cells; without one it copies the vertex buffer
// (+0x13c), index buffer (+0x140), FVF (+0xc) and the dword at +0x144 into the four output cells.
// FUNCTION: GP4 0x00466410
void __fastcall FUN_00466410(Unknown_00466410* self, void* /*edx*/, void** vbOut, void** ibOut, uint32_t* fvfOut,
                             uint32_t* countOut) {
    if (self->Mesh130 == nullptr) {
        *vbOut = self->VertexBuffer13c;
        *ibOut = self->IndexBuffer140;
        *fvfOut = self->Fvf0c;
        *countOut = self->Value144;
        return;
    }
    *fvfOut = self->Mesh130->GetFVF();
    *countOut = 0xffffffffu;
    self->Mesh130->GetVertexBuffer(vbOut);
    self->Mesh130->GetIndexBuffer(ibOut);
}
GP4_IMPL(0x00466410, FUN_00466410,
         "thiscall(ptr[0x150]:{*bytes, 0x130:nptr[0x20]:{0:ptr[0x40]:{0x18:u32{=0x0046b3b0}, 0x30:u32{=0x005a8580}, 0x34:u32{=0x005a8580}}, 0x10:i32}}, ptr[4]:bytes, ptr[4]:bytes, ptr[4]:bytes, ptr[4]:bytes) -> void")
