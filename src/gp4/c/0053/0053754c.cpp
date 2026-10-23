#include <gp4/gp4.h>
#include <gp4/flags.h>

// Releases the replay buffer block described at 0x008299a8 (byte +0xd flags: bit 7 = in use, bit 6 = skip;
// dword +0x10 size, dword +0x14 the memory, +0x18 its name). pushal/popal wrapped, so only the flags change.
// Logs "Releasing block : <name>" through 0x0054d7c0 / 0x005373bf, then GlobalHandle (thunk 0x005a4924) and
// GlobalFree (thunk 0x005a48d6) of the memory; any failure logs "Memory ext free failed" and shows the
// warning box "Memory release failed" / "Error" (0x0054c257, whose flags stay). The block is then cleared.
static __declspec(noinline) gp4::Regs Thread(const gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    return c;
}

// FUNCTION: GP4 0x0053754c
void __cdecl FUN_0053754c(gp4::Regs* r) {
    const uint32_t block = 0x008299a8u;
    const uint32_t state = GP4_FIELD(uint8_t, block, 0xd);
    gp4::Regs c = Thread(r);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(state & 0x80u));
    if ((state & 0x80u) != 0u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(state & 0x40u));
        if ((state & 0x40u) == 0u) {
            gp4::Regs log = c;
            log.eax = block + 0x18u;
            log.esi = 0x00829a74u;
            log.edi = 0x00823100u;
            gp4::call_regs(0x0054d7c0, log);
            log.esi = block + 0x18u;
            gp4::call_regs(0x0054d7c0, log);
            GP4_FIELD(uint8_t, log.edi, 0) = 0x0du;
            GP4_FIELD(uint8_t, log.edi, 1) = 0x0au;
            GP4_FIELD(uint8_t, log.edi, 2) = 0u;
            log.esi = 0x00823100u;
            gp4::call_regs(0x005373bf, log);

            bool failed = true;
            const uint32_t memory = GP4_FIELD(uint32_t, block, 0x14);
            gp4::Regs call = c;
            call.eax = memory;
            const uint32_t handle_args[1] = {memory};
            gp4::call_regs_stdcall(0x005a4924, call, handle_args);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(call.eax));
            if (call.eax != 0u) {
                const uint32_t handle = call.eax;
                const uint32_t free_args[1] = {handle};
                gp4::call_regs_stdcall(0x005a48d6, call, free_args);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(call.eax));
                failed = (call.eax != 0u);
            }
            if (failed) {
                gp4::Regs msg = c;
                msg.esi = 0x00829a8au;
                gp4::call_regs(0x005373bf, msg);
                const uint32_t box_args[2] = {0x008297aeu, 0x008297c4u};
                gp4::Regs box = c;
                gp4::call_regs_stdcall(0x0054c257, box, box_args);
                c.eflags = box.eflags;
            }
            GP4_FIELD(uint8_t, block, 0xd) = 0u;
            GP4_FIELD(uint32_t, block, 0x10) = 0u;
            GP4_FIELD(uint32_t, block, 0x14) = 0u;
        }
    }
    r->eflags = c.eflags;
}
GP4_IMPL(0x0053754c, FUN_0053754c, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x008299b5:u8{=0x80,0x80,0x80,0xc0,0x00,0x20}, 0x008299bc:u32{=0,0x1234,0x40000,0x7fff0000}, 0x00829778:u8{=0xff,0xff,0xff,0}, 0x00829777:u8{=0,1,2,2}, 0x00829779:u8{=0xff,0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}, 0x008339ae:u8{=0,1,2,0xff}}")
