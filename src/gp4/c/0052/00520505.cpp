#include <gp4/gp4.h>
#include <gp4/flags.h>

// Clears both request bytes, resets the three row-bound slots (0x005205cf), rewinds the save-slot
// ring index [0x679b44] and advances the ring (0x00520ad0). Both callees are pushal/popal wrappers:
// registers survive and `eflags` carries the flags of the last flag writer through them.
static void resetAndAdvance(gp4::Regs* r, uint32_t* eflags) {
    GP4_GLOBAL(uint8_t, 0x006f2f65) = 0;
    GP4_GLOBAL(uint8_t, 0x006f2f66) = 0;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eflags = *eflags;
    gp4::call_regs(0x005205cf, c);

    GP4_GLOBAL(uint32_t, 0x00679b44) = 0u;
    gp4::call_regs(0x00520ad0, c);
    *eflags = c.eflags;
}

// Replay/reset request handler. A request byte [0x6f2f66] == 0xff resets and advances the ring at
// once. Otherwise the byte [0x6f2f65] == 0xff does it only while a car record pointer [0x66d820] is
// set, and then marks that record (flag bits 0x01 and 0x80 at +0x82) when it is also the current car
// [0x679d30]. esi ends as the last pointer loaded; the flags are those of the last flag writer.
// FUNCTION: GP4 0x00520505
void __cdecl FUN_00520505(gp4::Regs* r) {
    uint32_t eflags = r->eflags;

    const uint32_t request = GP4_GLOBAL(uint8_t, 0x006f2f66);
    eflags = gp4::flags::merge(eflags, gp4::flags::sub8(request, 0xffu));
    if (request == 0xffu) {
        resetAndAdvance(r, &eflags);
        r->eflags = eflags;
        return;
    }

    const uint32_t pending = GP4_GLOBAL(uint8_t, 0x006f2f65);
    eflags = gp4::flags::merge(eflags, gp4::flags::sub8(pending, 0xffu));
    if (pending != 0xffu) {
        r->eflags = eflags;
        return;
    }

    const uint32_t replayCar = GP4_GLOBAL(uint32_t, 0x0066d820);
    r->esi = replayCar;
    eflags = gp4::flags::merge(eflags, gp4::flags::logic32(replayCar));
    if (replayCar == 0u) {
        r->eflags = eflags;
        return;
    }

    resetAndAdvance(r, &eflags);

    const uint32_t currentCar = GP4_GLOBAL(uint32_t, 0x00679d30);
    r->esi = currentCar;
    eflags = gp4::flags::merge(eflags, gp4::flags::sub32(currentCar, GP4_GLOBAL(uint32_t, 0x0066d820)));
    if (currentCar == GP4_GLOBAL(uint32_t, 0x0066d820)) {
        uint8_t* const flagByte = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(currentCar)) + 0x82;
        *flagByte = static_cast<uint8_t>(*flagByte | 0x01u);
        eflags = gp4::flags::merge(eflags, gp4::flags::logic8(*flagByte));
        *flagByte = static_cast<uint8_t>(*flagByte | 0x80u);
        eflags = gp4::flags::merge(eflags, gp4::flags::logic8(*flagByte));
    }
    r->eflags = eflags;
}
GP4_IMPL(0x00520505, FUN_00520505, "regs(eax:u32, esi:u32) -> (esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=rows_00520584+slot_00520b1b+copy_0063b814+links_0066fef0+ptrs_0066d818+ring_008943a0+records_008943a0+segw_00441e25+words_008943a0+ptr_0086850c+ring_00520ad0; gfields={0x006f2f65:u8{=0,0xff,0xff}, 0x006f2f66:u8{=0,0xff,0xff}, 0x0066d820:u32{=0,0x0066fef0,0x00670310}, 0x00679d30:u32{=0x0066fef0,0x00670310}, 0x0066ff72:u8, 0x00670392:u8{0,1,0x80,0x81,0x7e,0xff}}")
