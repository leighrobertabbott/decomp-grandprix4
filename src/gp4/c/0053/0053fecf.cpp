#include <gp4/gp4.h>
#include <gp4/flags.h>

// Front-end option loop. Each pass sets up the screen with 0x00540269 (eax = 0x88b), 0x00527f80
// (eax = 0x2ec) and 0x00541a0a, builds the state eax = 0x20 (ZF set after 0x00541a0a) or 0x34, lets
// 0x0053e4db update the item chain at 0x008423a2 and polls the menu 0x0053c8af (esi = 0x008423a2). Its result
// (anything above 5 counts as 6) picks the action through the jump table at 0x0053ff20:
//   0 -> text 0x88c, command 0x24;   1 -> 0x890, 0x54;   2 -> 0x88f, 0x25;   3 -> 0x88d, 0x52;
//   4 -> 0x88e, 0x53;               5 -> text 0x892, command 0x6a whose answer (above 2 counts as 2) picks
//   command 0x16, command 0x33 or nothing;
//   6 -> return, leaving eax = 0x0053ff38 and the flags of the table-address `add`.
// Every action then loops back to the start of the routine.
// FUNCTION: GP4 0x0053fecf
void __cdecl FUN_0053fecf(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    for (;;) {
        c.eax = 0x88bu;
        gp4::call_regs(0x00540269, c);
        c.eax = 0x2ecu;
        gp4::call_regs(0x00527f80, c);
        c.eax = 0u;
        gp4::call_regs(0x00541a0a, c);
        if ((c.eflags & gp4::ZF) == 0u) {
            c.eax |= 0x34u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        }
        c.eax |= 0x20u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        c.esi = 0x008423a2u;
        gp4::call_regs(0x0053e4db, c);
        c.esi = 0x008423a2u;
        gp4::call_regs(0x0053c8af, c);

        uint32_t index = c.eax;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(index, 7u));
        if (index >= 7u) {
            index = 6u;
        }
        c.eax = (index << 2) + 0x0053ff20u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(index << 2, 0x0053ff20u));

        if (index == 0u) {
            c.eax = 0x88cu;
            gp4::call_regs(0x00540269, c);
            c.eax = 0x24u;
            gp4::call_regs(0x00531f9c, c);
        } else if (index == 1u) {
            c.eax = 0x890u;
            gp4::call_regs(0x00540269, c);
            c.eax = 0x54u;
            gp4::call_regs(0x00531f9c, c);
        } else if (index == 2u) {
            c.eax = 0x88fu;
            gp4::call_regs(0x00540269, c);
            c.eax = 0x25u;
            gp4::call_regs(0x00531f9c, c);
        } else if (index == 3u) {
            c.eax = 0x88du;
            gp4::call_regs(0x00540269, c);
            c.eax = 0x52u;
            gp4::call_regs(0x00531f9c, c);
        } else if (index == 4u) {
            c.eax = 0x88eu;
            gp4::call_regs(0x00540269, c);
            c.eax = 0x53u;
            gp4::call_regs(0x00531f9c, c);
        } else if (index == 5u) {
            c.eax = 0x892u;
            gp4::call_regs(0x00540269, c);
            c.eax = 0x6au;
            gp4::call_regs(0x00531f9c, c);
            uint32_t answer = c.eax;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(answer, 3u));
            if (answer >= 3u) {
                answer = 2u;
            }
            c.eax = (answer << 2) + 0x0053ffe4u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(answer << 2, 0x0053ffe4u));
            if (answer == 0u) {
                c.eax = 0x16u;
                gp4::call_regs(0x00531f9c, c);
            } else if (answer == 1u) {
                c.eax = 0x33u;
                gp4::call_regs(0x00531f9c, c);
            }
        } else {
            *r = c;
            return;
        }
    }
}
GP4_IMPL(0x0053fecf, FUN_0053fecf, "regs(ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); emu=skip:win32 PeekMessageA")
