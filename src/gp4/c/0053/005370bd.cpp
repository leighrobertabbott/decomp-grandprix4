#include <gp4/gp4.h>
#include <gp4/flags.h>

// Looks for the sound CD drive: the 26-byte table at 0x0081ea08 holds a drive type per letter 'A'..'Z'
// (5 = CD-ROM). For the first letter whose entry is 5 it opens "X:\sound\pc\tk3.st1" (CreateFileA through
// the thunk 0x005a48b8: GENERIC_READ, no sharing, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL), stores the
// handle in [0x0081ea28], sets the open byte [0x0081ea2c], reads the file size (0x0053644d) and closes it
// again (0x0053646a), writes the letter into the first byte of the string "D:\grand prix 3" and returns
// eax = 1; with no CD-ROM entry it returns eax = 0. ecx and edi are saved and restored; edx is left as
// the CreateFileA call leaves it on the found path (callers read it). Flags: those 0x0053646a leaves
// (found) or the final `cmp ecx, 0x5a` (not found).
// FUNCTION: GP4 0x005370bd
void __cdecl FUN_005370bd(gp4::Regs* r) {
    const uint8_t* entry = GP4_ARRAY(const uint8_t, 0x0081ea08);
    uint32_t letter = 0x41u;
    for (;;) {
        if (*entry == 5u) {
            gp4::Regs c = *r;
            c.st_in = 0;
            c.st_out = 0;
            c.ecx = letter;
            c.edi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(entry));
            const uint32_t args[7] = {0x0082972au, 0x80000000u, 0u, 0u, 3u, 0x80u, 0u};
            gp4::call_regs_stdcall(0x005a48b8, c, args);

            GP4_GLOBAL(uint32_t, 0x0081ea28) = c.eax;
            GP4_GLOBAL(uint8_t, 0x0081ea2c) = 0xffu;
            c.ecx = letter;
            c.edi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(entry));
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xffffffffu));
            gp4::call_regs(0x0053644d, c);
            gp4::call_regs(0x0053646a, c);
            GP4_GLOBAL(uint8_t, 0x0081e5d9) = static_cast<uint8_t>(letter);

            r->eax = 1u;
            r->edx = c.edx;
            r->eflags = gp4::flags::merge(r->eflags, c.eflags);
            return;
        }
        entry += 1;
        letter += 1u;
        if (letter > 0x5au) {
            break;
        }
    }
    r->eax = 0u;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(letter, 0x5au));
}
GP4_IMPL(0x005370bd, FUN_005370bd, "regs(ecx:u32, edx:u32) -> (eax, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0081ea08*26/1:u8{=0,1,2,3,4,6,7,8,9,10,11,12,13,14,15,5}}")
