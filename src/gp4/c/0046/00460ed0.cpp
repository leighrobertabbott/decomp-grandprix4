#include <gp4/gp4.h>

typedef void*(__stdcall* GetProcessHeap_t)();
typedef int(__stdcall* HeapFree_t)(void* heap, uint32_t flags, void* mem);

// Scalar deleting destructor: runs the destructor body FUN_00460f00 on the object and frees the object
// itself from the process heap when bit 0 of flags is set. Returns this.
// FUNCTION: GP4 0x00460ed0
void* __fastcall FUN_00460ed0(void* self, void* /*edx*/, uint8_t flags) {
    gp4::thiscall_<0x00460f00, void>(self);
    if (flags & 1) {
        GP4_IAT(HeapFree_t, 0x005f02a0)(GP4_IAT(GetProcessHeap_t, 0x005f02a4)(), 0, self);
    }
    return self;
}
GP4_IMPL(0x00460ed0, FUN_00460ed0, "thiscall(ptr[0x40]:bytes, u32{0,1,2,3}) -> i32")
