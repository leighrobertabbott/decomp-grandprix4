#include <gp4/gp4.h>
#include <gp4/flags.h>

// Advances the position of the open file whose handle is 0x0081ea28 by eax bytes. eax = the number of
// bytes to advance from the current position 0x0082983c; the file pointer is moved to
// (eax + position - 1) with the SetFilePointer thunk 0x005a4936 (4 stdcall arguments: handle, offset, 0, 0;
// -1 = failure) and, if that worked, ONE byte (from 0x00822300) is written there with the WriteFile thunk
// 0x005a491e (handle, buffer, 1, &written at 0x0081ea3c, 0; 1 = success), which extends the file to the new
// position.
// Success: eax = the old position, the position advances by eax_in (stored unaligned at 0x00829b9f), CF
// is clear and the other flags are those of `add [0x82983c], ebx`. Failure: eax = the failing call's
// result, CF is set and the other flags are those of the `cmp eax, -1` / `cmp eax, 1` that failed.
// ebx, ecx, edx, ebp, esi and edi are saved and restored (push/pop).
// FUNCTION: GP4 0x00537d36
void __cdecl FUN_00537d36(gp4::Regs* r) {
    const uint32_t amount = r->eax;
    GP4_GLOBAL(uint32_t, 0x00829b9f) = amount;
    const uint32_t target = amount + GP4_GLOBAL(uint32_t, 0x0082983c) - 1u;

    const uint32_t moved = gp4::stdcall_<0x005a4936, uint32_t>(GP4_GLOBAL(uint32_t, 0x0081ea28), target, 0u, 0u);
    if (moved == 0xffffffffu) {
        r->eax = moved;
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(moved, 0xffffffffu) | gp4::flags::CF);
        return;
    }

    const uint32_t ok = gp4::stdcall_<0x005a491e, uint32_t>(GP4_GLOBAL(uint32_t, 0x0081ea28), 0x00822300u, 1u,
                                                             0x0081ea3cu, 0u);
    if (ok != 1u) {
        r->eax = ok;
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(ok, 1u) | gp4::flags::CF);
        return;
    }

    const uint32_t position = GP4_GLOBAL(uint32_t, 0x0082983c);
    const uint32_t step = GP4_GLOBAL(uint32_t, 0x00829b9f);
    GP4_GLOBAL(uint32_t, 0x0082983c) = position + step;
    r->eax = position;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(position, step) & ~static_cast<uint32_t>(gp4::flags::CF));
}
GP4_IMPL(0x00537d36, FUN_00537d36, "regs(eax:u32[0..0x1000]) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0081ea28:u32[0x3000..0x3ffc]}")
