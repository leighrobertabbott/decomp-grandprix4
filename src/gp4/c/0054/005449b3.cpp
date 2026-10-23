#include <gp4/gp4.h>
#include <gp4/flags.h>

// Kept out of line so the stores through the record pointer stay `[esi + off]` instead of folding into
// absolute addresses the original never names.
static __declspec(noinline) void SetTextRecord(uint32_t rec, uint32_t size, uint32_t buffer) {
    GP4_FIELD(uint32_t, rec, 0x3c) = size;
    GP4_FIELD(uint32_t, rec, 0x38) = buffer;
}

// Loads the "TEXT.TXT" record (0x008319cd): after the pushal-wrapped call 0x00503530(-1) (its flags stay,
// popal restores the registers) it stores the size 0x52 * ecx at +0x3c and the buffer pointer [0x00831568]
// at +0x38 and runs the file selector 0x0052e1bc on the record. When that leaves CF clear the file is
// handled by 0x00536096 and, when that leaves CF clear too, the message record 0x00831a29 is shown with
// 0x0053c8c8 and CF is cleared (clc). edx:eax is the product of the `mul`; one register block is
// threaded through the callees and the exit flags are the last callee's.
// FUNCTION: GP4 0x005449b3
void __cdecl FUN_005449b3(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    {
        gp4::Regs t = c;
        const uint32_t args[1] = {0xffffffffu};
        gp4::call_regs_stdcall(0x00503530, t, args);
        c.eflags = t.eflags;
    }

    const uint64_t product = static_cast<uint64_t>(0x52u) * static_cast<uint64_t>(c.ecx);
    const uint32_t low = static_cast<uint32_t>(product);
    const uint32_t high = static_cast<uint32_t>(product >> 32);
    c.eax = low;
    c.edx = high;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::szp(low, 32) | (high != 0u ? (gp4::flags::CF | gp4::flags::OF) : 0u));

    c.esi = 0x008319cdu;
    c.eax = GP4_GLOBAL(uint32_t, 0x00831568);
    SetTextRecord(c.esi, low, c.eax);
    c.esi = 0x008319cdu;
    gp4::call_regs(0x0052e1bc, c);
    if ((c.eflags & gp4::flags::CF) == 0u) {
        gp4::call_regs(0x00536096, c);
        if ((c.eflags & gp4::flags::CF) == 0u) {
            c.esi = 0x00831a29u;
            gp4::call_regs(0x0053c8c8, c);
            c.eflags &= ~gp4::flags::CF;
        }
    }
    *r = c;
}
GP4_IMPL(0x005449b3, FUN_005449b3, "regs(ebx:u32, ecx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=pool_005389b9+cell_00845192+rec_0052e42f+lower_00833e18+name_0082471a+surfcopy_00549d55; gfields={0x00a562e9:u8{=1,0xff}, 0x00835846*0x640/4:ptr[64]:layout=msgtxt_00536920}; emu=skip:win32 SetCurrentDirectoryA+PeekMessageA")
