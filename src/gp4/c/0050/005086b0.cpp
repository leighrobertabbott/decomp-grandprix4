#include <gp4/gp4.h>

typedef int(__stdcall* PeekMessageA_t)(void* msg, void* window, uint32_t filterMin, uint32_t filterMax, uint32_t remove);
typedef int(__stdcall* GetMessageA_t)(void* msg, void* window, uint32_t filterMin, uint32_t filterMax);
typedef int(__stdcall* TranslateMessage_t)(void* msg);
typedef int(__stdcall* DispatchMessageA_t)(void* msg);

// Message pump: while PeekMessageA sees a pending message in the MSG at 0x00b1c7f4, takes it with GetMessageA
// (returns on WM_QUIT, skips the error result -1), sets the flag byte 0x0066d0d9 when the message id (+4 of
// the MSG, 0x00b1c7f8) equals the dword 0x00b1c7dc, then translates and dispatches it. Every exit leaves
// eax = 0 (the failed Peek/Get result), which callers read.
// FUNCTION: GP4 0x005086b0
int32_t __cdecl FUN_005086b0() {
    void* msg = GP4_ARRAY(void, 0x00b1c7f4);
    PeekMessageA_t peekMessage = GP4_IAT(PeekMessageA_t, 0x005f0300);
    if (peekMessage(msg, 0, 0, 0, 0) != 0) {
        GetMessageA_t getMessage = GP4_IAT(GetMessageA_t, 0x005f02fc);
        TranslateMessage_t translateMessage = GP4_IAT(TranslateMessage_t, 0x005f02f8);
        DispatchMessageA_t dispatchMessage = GP4_IAT(DispatchMessageA_t, 0x005f02f4);
        do {
            int got = getMessage(msg, 0, 0, 0);
            if (got != -1) {
                if (got == 0) {
                    return 0;
                }
                if (GP4_GLOBAL(uint32_t, 0x00b1c7f8) == GP4_GLOBAL(uint32_t, 0x00b1c7dc)) {
                    GP4_GLOBAL(uint8_t, 0x0066d0d9) = 1;
                }
                translateMessage(msg);
                dispatchMessage(msg);
            }
        } while (peekMessage(msg, 0, 0, 0, 0) != 0);
    }
    return 0;
}
GP4_IMPL(0x005086b0, FUN_005086b0, "cdecl() -> i32; globals=fuzz:i32; emu=skip:win32 PeekMessageA+GetMessageA+TranslateMessage+DispatchMessageA")
