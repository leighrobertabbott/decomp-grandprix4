#include <gp4/gp4.h>
#include <gp4/flags.h>

// When the byte flag [0x0066d7a4] is clear and the record pointer [0x00679d2c] (loaded into esi) is non-null,
// sets bit 0x20 of the record's byte +0x83 and runs 0x00514ab5 with esi = the record. Otherwise it
// returns at once with esi unchanged (flag set) or null (no record), and the flags of the test/or
// that decided. The other registers pass through to 0x00514ab5 and its callees (edi is the text
// output cursor of the readout writer).
// FUNCTION: GP4 0x00514dcf
void __cdecl FUN_00514dcf(gp4::Regs* r) {
    const uint32_t flag = GP4_GLOBAL(uint8_t, 0x0066d7a4);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(flag));
    if (flag != 0u) {
        return;
    }
    r->esi = GP4_GLOBAL(uint32_t, 0x00679d2c);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(r->esi));
    if (r->esi == 0u) {
        return;
    }
    uint8_t* const bits = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->esi + 0x83u));
    *bits = static_cast<uint8_t>(*bits | 0x20u);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(*bits));
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    gp4::call_regs(0x00514ab5, c);
    *r = c;
}
GP4_IMPL(0x00514dcf, FUN_00514dcf, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, edi:ptr[0x100]:bytes, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=readout_00515187+glyph_0051d329+carbg_0066fef0+order_00418f8f+state_0040f898+engine_00413606+state_00404ed0+state_00404f33+drive_004054e6+lanes_00429fcd+state_0041242f+disp_005141b8+h4_005223fe+bits_005174cb+links_00521d6f+events_00514152+times_00513f45+carno_0066ff6c+cars_004362a9+due_0066ffb0+pair_00514584+state_00432a8b+player_0040f8d9; gfields={0x0066d7a4:u8{=0,0,1}, 0x00679d2c:u32{=0,0x0066fef0,0x0067030c,0x00670728,0x00670b44,0x00670f60}}")
