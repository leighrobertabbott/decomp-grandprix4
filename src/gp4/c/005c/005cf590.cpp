#include <gp4/gp4.h>
#include <gp4/d3d8.h>

typedef void(__stdcall* OutputDebugStringA_t)(const char* text);

#pragma pack(push, 1)
struct Unknown_005cf590_Node {
    uint8_t Unknown00[0x50];
    Unknown_005cf590_Node* Next50;
};

struct Unknown_005cf590 {
    IDirect3DVertexBuffer8* VertexBuffer00;  // "Text VB"
    uint8_t Unknown04[4];
    Unknown_005cf590_Node* List08;           // singly linked list, next at +0x50
    Unknown_005cf590_Node* Cursor0c;
};
#pragma pack(pop)

// Releases the text renderer's resources: frees every node of the list at +8 (the next link is read
// before each free), then unbinds stream 0 and releases the vertex buffer at +0, logging
// "Failed To Release Text VB!" when references remain.
// FUNCTION: GP4 0x005cf590
void __fastcall FUN_005cf590(Unknown_005cf590* self, void* /*edx*/) {
    Unknown_005cf590_Node* node = self->List08;
    self->Cursor0c = node;
    while (node != nullptr) {
        self->Cursor0c = node->Next50;
        gp4::cdecl_<0x00446a60, int>(node);
        node = self->Cursor0c;
    }
    self->Cursor0c = nullptr;
    self->List08 = nullptr;
    if (self->VertexBuffer00 != nullptr) {
        GP4_D3D_DEVICE->SetStreamSource(0, nullptr, 0);
        if (self->VertexBuffer00->Release() != 0) {
            GP4_IAT(OutputDebugStringA_t, 0x005f0290)(GP4_ARRAY(const char, 0x009edb18));
        }
        self->VertexBuffer00 = nullptr;
    }
}
GP4_IMPL(0x005cf590, FUN_005cf590,
         "thiscall(ptr[0x20]:{0:nptr[16]:com=IDirect3DVertexBuffer8, 8:nptr[0x58]:{0x50:nptr[0x58]:{0x50:nptr[0x58]:{0x50:u32{=0}}}}}) -> void; globals=layout=d3ddev_00b2e808")
