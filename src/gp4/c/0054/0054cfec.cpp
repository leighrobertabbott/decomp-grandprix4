#include <gp4/gp4.h>

// Address of entry `index` of the stream-pointer table at 0x00835846 (0x835846 + index * 4).
static __declspec(noinline) uint32_t TableAt(uint32_t index) {
    return (index << 2) + 0x00835846u;
}

// Fills a table of 4 pointers at 0x00835846 + 0xbc4 * 4: the first min([0x0082915a], 4) entries each
// get the current byte-code stream position (starting at 0x00829162), which is then advanced past one
// zero-terminated entry with the skipper 0x0054d0b9; the remaining 4 - [0x0082915a] entries get the
// address 0x00835807 (the empty entry). All registers are saved with pushal/popal. The `cmp ecx, 0 /
// jae` clamp of the second count is always taken (unsigned >= 0), so a count above 4 would store
// 0xffffffff words and never returns normally.
// FUNCTION: GP4 0x0054cfec
void __cdecl FUN_0054cfec() {
    uint32_t* entry = reinterpret_cast<uint32_t*>(TableAt(0xbc4u));
    uint32_t stream = 0x00829162u;

    uint32_t count = GP4_GLOBAL(uint32_t, 0x0082915a);
    if (count > 4u) {
        count = 4u;
    }
    while (count != 0u) {
        *entry = stream;
        ++entry;
        gp4::Regs c = {};
        c.esi = stream;
        c.edi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(entry));
        c.ecx = count;
        gp4::call_regs(0x0054d0b9, c);
        stream = c.esi;
        --count;
    }

    uint32_t rest = 4u - GP4_GLOBAL(uint32_t, 0x0082915a);
    while (rest != 0u) {
        *entry = 0x00835807u;
        ++entry;
        --rest;
    }
}
GP4_IMPL(0x0054cfec, FUN_0054cfec, "cdecl() -> void; globals=fuzz:i32; gfields={0x0082915a:u32{=0,1,2,3,4,0xfffffff0,0xfffffffc,0xffffffff}, 0x00829162*64/1:u8{=0,0,0x14,0x20,0x41,0xff}}")
