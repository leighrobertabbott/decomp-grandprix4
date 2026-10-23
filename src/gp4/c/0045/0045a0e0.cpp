#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_0045a0e0 {
    void* Vtable00;
    void* Buffer04;
    uint32_t Size08;
};
#pragma pack(pop)

typedef void*(__stdcall* GetProcessHeap_t)(void);
typedef int(__stdcall* HeapFree_t)(void*, uint32_t, void*);

// Destructor body: sets the vtable pointer to 0x005f0588 and frees the heap block at +4, clearing +4 and +8.
// eax leaves holding what HeapFree returned, or 0 (the null block pointer) when there was nothing to free.
// FUNCTION: GP4 0x0045a0e0
int32_t __fastcall FUN_0045a0e0(Unknown_0045a0e0* self, void* /*edx*/) {
    void* mem = self->Buffer04;
    int32_t result = 0;
    self->Vtable00 = reinterpret_cast<void*>(0x005f0588);
    if (mem != nullptr) {
        HeapFree_t heapFree = GP4_IAT(HeapFree_t, 0x005f02a0);
        GetProcessHeap_t getHeap = GP4_IAT(GetProcessHeap_t, 0x005f02a4);
        result = heapFree(getHeap(), 0, mem);
        self->Buffer04 = nullptr;
        self->Size08 = 0;
    }
    return result;
}
GP4_IMPL(0x0045a0e0, FUN_0045a0e0, "thiscall(ptr[0x10]:{4:nptr[0x40]:bytes, 8:u32}) -> i32")
