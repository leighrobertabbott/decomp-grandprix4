#include <gp4/gp4.h>
#include <gp4/flags.h>

// Input handler (+0x1a) of the car-slot list items (ebx = the list cell [item+0xe], 0x0081d314 for the twelve static
// items), keyed by the command in edx. Command 2 (select): the entry byte cell[0xc + [0x00abc088]] is compared with
// the current car slot [0x007c2f28]; when it differs the page is rebuilt: 0x0052a060, 0x0052a0ec and 0x0052a1a0
// run with the old slot, the slot dword becomes the entry, then 0x0052a090, 0x0052a12d, 0x0052a030, the page refreshes
// 0x0052a545 and 0x005413e9 run and the byte [0x0081e4fb] becomes 0xff. Commands 5 and 6 clear the dword [0x0082fd88];
// other commands do nothing. The command-2 path is wrapped in pushal/popal, so every register comes back as it was;
// edx is then set to 0 and the flags are those of the last compare (or of the last callee).
// FUNCTION: GP4 0x0052a9d1
void __cdecl FUN_0052a9d1(gp4::Regs* r) {
    const uint32_t command = r->edx;
    uint32_t arith;

    if (command == 2u) {
        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.st_xin_mask = 0;
        c.st_xout_mask = 0;

        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(command, 2u));

        const uint32_t cell = GP4_GLOBAL(uint32_t, 0x00abc088) + 0xcu + r->ebx;
        const uint32_t entry = *reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(cell));
        const uint32_t current = GP4_GLOBAL(uint32_t, 0x007c2f28);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(entry, current));
        if (entry != current) {
            c.eax = entry;
            gp4::call_regs(0x0052a060, c);
            gp4::call_regs(0x0052a0ec, c);
            gp4::call_regs(0x0052a1a0, c);
            c.eax = entry;
            GP4_GLOBAL(uint32_t, 0x007c2f28) = entry;
            gp4::call_regs(0x0052a090, c);
            gp4::call_regs(0x0052a12d, c);
            gp4::call_regs(0x0052a030, c);
            gp4::call_regs(0x0052a545, c);
            gp4::call_regs(0x005413e9, c);
            GP4_GLOBAL(uint8_t, 0x0081e4fb) = 0xffu;
        }
        arith = c.eflags;
    } else if (command == 5u) {
        arith = gp4::flags::sub32(command, 5u);
        GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
    } else if (command == 6u) {
        arith = gp4::flags::sub32(command, 6u);
        GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
    } else {
        arith = gp4::flags::sub32(command, 6u);
    }

    r->edx = 0u;
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x0052a9d1, FUN_0052a9d1, "regs(eax:u32, ebx:u32{=0x0081d314}, ecx:u32, edx:u32{=2,2,2,2,0,1,3,4,5,6,7}, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=session_004fd1a0+trk_007ad894+ramp_0081d1f2+menu_00529408+ent_0052a0ec+drv_0052aa3f; gfields={0x00abc088:u32[0..21]}")
