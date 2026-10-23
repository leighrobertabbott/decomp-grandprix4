#include <gp4/gp4.h>
#include <gp4/x87.h>
#include <gp4/flags.h>

// pushal/popal set-up routine (called by 0x00408478 and 0x00412772 before the other set-up steps): converts the
// f64 parameter block 0x0062ec20..0x0062f230, scaled by the f64 factors 0x00601400..0x00601470 and the constants
// at 0x006f29b4..0x006f2b04, into the integer/f64 working values 0x006012c0..0x006013dc (fistp in the current
// rounding mode, 80-bit intermediates kept on the x87 stack exactly as the original chains them), and adds the
// first integer [0x0060131c] to the five dwords 0x00627b68 into 0x0088ff1c. Every register is restored; the
// flags are those of the last integer instruction, `add eax, edx` of [0x00601360] = 0x0051fc61() + [0x006f2bf4].
#define GP4_F64(addr) gp4::x87::ext(GP4_GLOBAL(double, addr))

// FUNCTION: GP4 0x004112e3
void __cdecl FUN_004112e3(gp4::Regs* r) {
    using gp4::x87::Ext;
    using gp4::x87::fistp32;
    using gp4::x87::narrow;

    GP4_GLOBAL(int32_t, 0x0060131c) = fistp32(GP4_GLOBAL(double, 0x0062ed20));
    GP4_GLOBAL(int32_t, 0x00601320) = fistp32(GP4_GLOBAL(double, 0x0062ed28));
    GP4_GLOBAL(int32_t, 0x00601324) = fistp32(GP4_GLOBAL(double, 0x0062ed30));
    for (int i = 0; i != 5; ++i) {
        GP4_ARRAY(int32_t, 0x0088ff1c)[i] = GP4_ARRAY(int32_t, 0x00627b68)[i] + GP4_GLOBAL(int32_t, 0x0060131c);
    }

    GP4_GLOBAL(int32_t, 0x00601314) = fistp32(GP4_GLOBAL(double, 0x0062ed10));
    GP4_GLOBAL(int32_t, 0x00601318) = fistp32(GP4_GLOBAL(double, 0x0062ed18));
    GP4_GLOBAL(int32_t, 0x00601310) = fistp32(GP4_GLOBAL(double, 0x0062ed08));
    GP4_GLOBAL(int32_t, 0x00601328) = fistp32(GP4_GLOBAL(double, 0x0062ed38));
    GP4_GLOBAL(int32_t, 0x006013a8) = fistp32(GP4_F64(0x0062ed40) * GP4_F64(0x00601420) * GP4_F64(0x00601420) *
                                              GP4_F64(0x00601470) * GP4_F64(0x006f2ad4));
    const Ext angle = GP4_F64(0x0062ed48) * GP4_F64(0x006f2b04);
    GP4_GLOBAL(int32_t, 0x00601330) = fistp32(angle);
    GP4_GLOBAL(int32_t, 0x0060132c) = fistp32(angle);
    GP4_GLOBAL(int32_t, 0x006013bc) = fistp32(GP4_F64(0x0062f230) * GP4_F64(0x00601468));

    GP4_GLOBAL(int32_t, 0x006012f0) = fistp32(GP4_F64(0x0062ec20) * GP4_F64(0x00601400));
    GP4_GLOBAL(int32_t, 0x006012f4) = fistp32(GP4_F64(0x0062ec28) * GP4_F64(0x00601400));
    GP4_GLOBAL(int32_t, 0x006012f8) = fistp32(GP4_F64(0x0062ec38) * GP4_F64(0x00601400));
    GP4_GLOBAL(int32_t, 0x006012fc) = fistp32(GP4_F64(0x0062ec48) * GP4_F64(0x00601400));
    GP4_GLOBAL(int32_t, 0x00601300) = fistp32(GP4_F64(0x0062ec50) * GP4_F64(0x00601400));
    GP4_GLOBAL(int32_t, 0x00601304) = fistp32(GP4_F64(0x0062ec58) * GP4_F64(0x00601400));

    const Ext unit = GP4_F64(0x0062ec60) / gp4::x87::ext_one();
    GP4_GLOBAL(double, 0x006012c0) = narrow(unit * unit);

    const uint32_t centred = ((GP4_GLOBAL(uint32_t, 0x0062ec68) - 0x4000u) >> 1) + 0x4000u;
    const int64_t product = static_cast<int64_t>(static_cast<int32_t>(centred)) * GP4_GLOBAL(int32_t, 0x0062ec6c);
    GP4_GLOBAL(uint32_t, 0x006f2bf4) = static_cast<uint32_t>(static_cast<uint64_t>(product) >> 14) - 1u;
    GP4_GLOBAL(double, 0x006012d0) = narrow(GP4_F64(0x0062ec70) / gp4::x87::ext_i32(GP4_GLOBAL(int32_t, 0x006f2bf4)));

    GP4_GLOBAL(double, 0x006012d8) =
        narrow((GP4_F64(0x0062ec80) * GP4_F64(0x00601428)) / (GP4_F64(0x006f2a7c) * GP4_F64(0x00601400)));
    GP4_GLOBAL(double, 0x006012e0) =
        narrow((GP4_F64(0x0062ec88) * GP4_F64(0x00601428)) / (GP4_F64(0x006f2a7c) * GP4_F64(0x00601400)));

    const Ext front = GP4_F64(0x0062ed60) * GP4_F64(0x00601408);
    GP4_GLOBAL(int32_t, 0x006013d4) = fistp32(front);
    const Ext front_round = front * (gp4::x87::ext_pi() * GP4_F64(0x006f2a64));
    GP4_GLOBAL(int32_t, 0x006013d8) = fistp32(front_round);
    GP4_GLOBAL(double, 0x006013c0) =
        narrow((gp4::x87::ext_one() * GP4_F64(0x006f2aac)) / (front_round * GP4_F64(0x006f29f4)));
    GP4_GLOBAL(double, 0x006013c8) = narrow(gp4::x87::ext_one() / (GP4_F64(0x0062ed60) * GP4_F64(0x00601418)));

    const Ext rear = GP4_F64(0x0062ed68) * GP4_F64(0x00601408);
    GP4_GLOBAL(int32_t, 0x006013d0) = fistp32(rear);
    GP4_GLOBAL(int32_t, 0x006013dc) = fistp32(rear * (gp4::x87::ext_pi() * GP4_F64(0x006f2a64)));

    GP4_GLOBAL(int32_t, 0x00601334) = fistp32(GP4_F64(0x0062eda8) * GP4_F64(0x00601408));
    const Ext first = GP4_F64(0x0062edb0) * GP4_F64(0x00601408);
    GP4_GLOBAL(int32_t, 0x00601338) = fistp32(first);
    GP4_GLOBAL(int32_t, 0x0060133c) = fistp32(first * GP4_F64(0x006f2a54));
    const Ext second = GP4_F64(0x0062edb8) * GP4_F64(0x00601408);
    GP4_GLOBAL(int32_t, 0x00601340) = fistp32(second);
    GP4_GLOBAL(int32_t, 0x00601344) = fistp32(second * GP4_F64(0x006f2a54));
    GP4_GLOBAL(int32_t, 0x00601348) =
        fistp32((GP4_F64(0x0062edb8) + GP4_F64(0x0062edb0)) * GP4_F64(0x006f2a44) * GP4_F64(0x00601408));
    GP4_GLOBAL(int32_t, 0x00601350) = fistp32(gp4::x87::fchs(GP4_F64(0x0062eda0)) * GP4_F64(0x00601408));
    GP4_GLOBAL(int32_t, 0x0060134c) = fistp32((GP4_F64(0x0062eda8) + GP4_F64(0x0062eda0)) * GP4_F64(0x00601408));
    GP4_GLOBAL(int32_t, 0x00601354) = fistp32(GP4_F64(0x0062edc8) * GP4_F64(0x00601408));
    GP4_GLOBAL(int32_t, 0x00601358) = fistp32(GP4_F64(0x0062edc0) * GP4_F64(0x00601408) * GP4_F64(0x006f2a54));

    GP4_GLOBAL(int32_t, 0x006f2bf4) = fistp32((GP4_F64(0x0062ec90) / GP4_F64(0x0062eda8)) * GP4_F64(0x006f2b04));
    const uint32_t ratio = GP4_GLOBAL(uint32_t, 0x006f2bf4);
    GP4_GLOBAL(uint32_t, 0x00601308) = 0u - ratio;
    GP4_GLOBAL(uint32_t, 0x0060130c) = ratio + 0x4000u;
    GP4_GLOBAL(double, 0x006012e8) =
        narrow((GP4_F64(0x006f2b04) / gp4::x87::ext_i32(GP4_GLOBAL(int32_t, 0x0060130c))) * GP4_F64(0x006012e0));
    GP4_GLOBAL(int32_t, 0x0060135c) = fistp32(GP4_F64(0x0062ed98) * GP4_F64(0x00601410));

    const uint32_t constant = static_cast<uint32_t>(gp4::cdecl_<0x0051fc61, int32_t>());
    GP4_GLOBAL(uint32_t, 0x00601368) = constant;
    GP4_GLOBAL(int32_t, 0x006f2bf4) = fistp32(GP4_F64(0x0062ed90) * GP4_F64(0x00601410));
    const uint32_t offset = GP4_GLOBAL(uint32_t, 0x006f2bf4);
    GP4_GLOBAL(uint32_t, 0x00601360) = constant + offset;
    GP4_GLOBAL(int32_t, 0x00601364) = fistp32((GP4_F64(0x0062ed88) + GP4_F64(0x0062eda0)) * GP4_F64(0x00601410));
    GP4_GLOBAL(int32_t, 0x0060136c) = fistp32(GP4_F64(0x0062ed90) * GP4_F64(0x00601408));

    const Ext lever_a = (GP4_F64(0x0062ec50) + GP4_F64(0x0062ec58)) * GP4_F64(0x006f2a54) + GP4_F64(0x0062ed90);
    GP4_GLOBAL(int32_t, 0x006013b4) = fistp32(
        (lever_a / ((GP4_F64(0x0062edb8) + GP4_F64(0x0062edb0)) * GP4_F64(0x006f2a54))) * GP4_F64(0x006f2b04));
    const Ext lever_b = (GP4_F64(0x0062ec50) + GP4_F64(0x0062ec58)) * GP4_F64(0x006f2a54) + GP4_F64(0x0062ed90);
    GP4_GLOBAL(int32_t, 0x006013b8) = fistp32((lever_b / GP4_F64(0x0062eda8)) * GP4_F64(0x006f2b04));

    GP4_GLOBAL(int32_t, 0x00601394) = fistp32(GP4_F64(0x0062ed50) * GP4_F64(0x00601470));
    GP4_GLOBAL(int32_t, 0x00601390) = fistp32(GP4_F64(0x0062ed58) * GP4_F64(0x00601470));
    GP4_GLOBAL(int32_t, 0x00601398) =
        fistp32((GP4_F64(0x0062ed50) + GP4_F64(0x0062ed58)) * GP4_F64(0x006f2a64) * GP4_F64(0x00601470));
    GP4_GLOBAL(int32_t, 0x00601388) = fistp32(GP4_F64(0x0062edd0) * GP4_F64(0x00601470));
    GP4_GLOBAL(int32_t, 0x0060138c) = fistp32(GP4_F64(0x0062edd8) * GP4_F64(0x00601470));
    GP4_GLOBAL(int32_t, 0x0060137c) =
        fistp32(GP4_F64(0x0062ede8) * GP4_F64(0x00601420) * GP4_F64(0x00601420) * GP4_F64(0x00601470));
    GP4_GLOBAL(int32_t, 0x00601380) =
        fistp32(GP4_F64(0x0062edf0) * GP4_F64(0x00601420) * GP4_F64(0x00601420) * GP4_F64(0x00601470));
    GP4_GLOBAL(int32_t, 0x00601384) =
        fistp32(GP4_F64(0x0062edf8) * GP4_F64(0x00601420) * GP4_F64(0x00601420) * GP4_F64(0x00601470));

    const Ext total = GP4_F64(0x0062ede0);
    GP4_GLOBAL(int32_t, 0x00601370) = fistp32((GP4_F64(0x0062ede8) / total) * GP4_F64(0x00601420) *
                                              GP4_F64(0x00601420) * GP4_F64(0x006f2ae4) * GP4_F64(0x006f2ae4));
    GP4_GLOBAL(int32_t, 0x00601374) = fistp32((GP4_F64(0x0062edf0) / total) * GP4_F64(0x00601420) *
                                              GP4_F64(0x00601420) * GP4_F64(0x006f2ae4) * GP4_F64(0x006f2ae4));
    GP4_GLOBAL(int32_t, 0x00601378) = fistp32((GP4_F64(0x0062edf8) / total) * GP4_F64(0x00601420) *
                                              GP4_F64(0x00601420) * GP4_F64(0x006f2ae4) * GP4_F64(0x006f2ae4));

    GP4_GLOBAL(int32_t, 0x006013ac) = fistp32(GP4_F64(0x0062ee78) * GP4_F64(0x006f29bc));
    GP4_GLOBAL(int32_t, 0x006013b0) =
        fistp32(GP4_F64(0x0062ee88) * GP4_F64(0x006f29b4) * GP4_F64(0x0062ed68) * GP4_F64(0x00601408));
    GP4_GLOBAL(int32_t, 0x0060139c) = fistp32(GP4_F64(0x0062ed70) * GP4_F64(0x006f2ad4));
    const Ext share = (GP4_F64(0x0062ed78) / GP4_F64(0x006f2ac4)) * GP4_F64(0x0062ed70);
    GP4_GLOBAL(int32_t, 0x006013a4) = fistp32(share * GP4_F64(0x006f2ad4));
    GP4_GLOBAL(int32_t, 0x006013a0) = fistp32((gp4::x87::fchs(share) + GP4_F64(0x0062ed70)) * GP4_F64(0x006f2ad4));

    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(constant, offset));
}
GP4_IMPL(0x004112e3, FUN_004112e3, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x0062ec20*9/8:f64, 0x0062ec68:u32, 0x0062ec6c:i32, 0x0062ec70*5/8:f64, 0x0062ed08*49/8:f64, 0x0062f230:f64, 0x00601400*15/8:f64, 0x00627b68*5/4:i32}")
