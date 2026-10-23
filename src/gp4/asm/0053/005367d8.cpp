#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sets the current directory for the game's data drive, retrying until the CD is found. A signed byte
// compare of al with the low byte of [0x008339ae] picks the target: not above it, the hard-disk root "C:\" is set
// with 0x005368c3 and the routine ends with that routine's eax and flags. Above it, "D:\grand prix 3" is set;
// CF clear (success) ends the routine. On failure, a nonzero re-entry guard [0x0081ea40] ends it with CF set
// (stc over the flags of the compare); otherwise the guard is raised, the prompt routine 0x005368f2 runs and,
// when it returns 0, the CD-drive search 0x005370bd (which rewrites the drive letter of the string). The guard
// is lowered again; a zero result retries the directory change, a nonzero one ends with CF set (stc over
// the flags of `or eax, eax`). Registers thread through the callees like 0x005367b9.
// FUNCTION: GP4 0x005367d8
void __cdecl FUN_005367d8(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const int8_t selector = static_cast<int8_t>(r->eax);
    const int8_t limit = static_cast<int8_t>(GP4_GLOBAL(uint8_t, 0x008339ae));
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(r->eax, GP4_GLOBAL(uint8_t, 0x008339ae)));

    if (selector <= limit) {
        c.eax = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x0081e6ea)));
        gp4::call_regs(0x005368c3, c);
    } else {
        for (;;) {
            c.eax = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x0081e5d9)));
            gp4::call_regs(0x005368c3, c);
            if ((c.eflags & gp4::CF) == 0u) {
                break;
            }

            const uint32_t guard = GP4_GLOBAL(uint32_t, 0x0081ea40);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(guard, 0u));
            if (guard != 0u) {
                c.eflags |= gp4::CF;
                break;
            }

            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(guard, c.eflags));
            GP4_GLOBAL(uint32_t, 0x0081ea40) = guard + 1u;
            gp4::call_regs(0x005368f2, c);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
            if (c.eax == 0u) {
                gp4::call_regs(0x005370bd, c);
            }
            const uint32_t raised = GP4_GLOBAL(uint32_t, 0x0081ea40);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(raised, c.eflags));
            GP4_GLOBAL(uint32_t, 0x0081ea40) = raised - 1u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
            if (c.eax != 0u) {
                c.eflags |= gp4::CF;
                break;
            }
        }
    }

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x005367d8, FUN_005367d8, "regs(eax:u32, ecx:u32, edx:u32) -> (eax, ecx, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0081ea40:u32{=0,0,1}, 0x007aafd3:u8{=0,1,2}, 0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x008293ec:u32{=0xffffffff,0,1}, 0x008293f4:u32[0..0x3ff], 0x008293f8:u32[0..0x3ff], 0x0081ea08*26/1:u8{=0,1,2,3,4,6,7,8,9,10,11,12,13,14,15,5}}")
