#include <gp4/gp4.h>
#include <gp4/flags.h>

// Kept out of line so that each arm keeps its own call (MSVC otherwise merges calls that differ only in the
// callee address into one call with a selected address, hiding the callees from the shape audit).
static __declspec(noinline) void read_block(gp4::Regs& c) { gp4::call_regs(0x00538162, c); }
static __declspec(noinline) void write_block(gp4::Regs& c) { gp4::call_regs(0x005381e6, c); }
static __declspec(noinline) void rebuild_list(gp4::Regs& c) { gp4::call_regs(0x005420a8, c); }
static __declspec(noinline) void reset_mode(gp4::Regs& c) { gp4::call_regs(0x0053826a, c); }
static __declspec(noinline) void close_file(gp4::Regs& c) { gp4::call_regs(0x00538264, c); }

// `rep movsb`: ecx bytes from [esi] to [edi], stepping with the direction flag; ecx, esi and edi come back
// as the instruction leaves them.
static __declspec(noinline) void copy_bytes(gp4::Regs& c) {
    const int32_t step = ((c.eflags & 0x400u) != 0u) ? -1 : 1;
    while (c.ecx != 0u) {
        GP4_FIELD(uint8_t, c.edi, 0) = GP4_FIELD(uint8_t, c.esi, 0);
        c.esi += static_cast<uint32_t>(step);
        c.edi += static_cast<uint32_t>(step);
        --c.ecx;
    }
}

// Deletes the datalog channel record whose index is in eax (the counterpart of 0x00537fb6, which reads one).
// Mode byte [0x00829ba3] = 0: returns at once (the flags of `cmp byte, 0`). Otherwise 0x00538112 opens the save
// file and the index must be below the count [0x00830bac]. The 0x20-byte records after it each have their body
// ([record + 0x1c], [record + 0] * 0x1b bytes) read into the buffer [0x006975cc] by 0x00538162 and written back
// by 0x005381e6 at a position moved down by the deleted body size [0x00829c40]; a failure of either closes
// the file (0x00538264) and resets the log mode (0x0053826a). On success the later records are moved down
// over the deleted one (rep movsb), [0x00829bac] is reduced by the body size, the count [0x00830bac] by one,
// the file is closed and the list is rebuilt by 0x005420a8. Registers and flags come back as the last callee
// leaves them.
// FUNCTION: GP4 0x00538019
void __cdecl FUN_00538019(gp4::Regs* r) {
    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x00829ba3);
    if (mode == 0u) {
        // pushal; mov esi, 0x5380f6; call 0x54e232 (a bare ret); popal: only the flags of the cmp remain.
        gp4::cdecl_<0x0054e232, void>();
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(mode, 0u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x00538112, c);
    const uint32_t index = c.eax;
    const uint32_t count = GP4_GLOBAL(uint32_t, 0x00830bac);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(index, count));
    bool ok = index < count;
    if (ok) {
        GP4_GLOBAL(uint32_t, 0x00829c3c) = index;
        c.ebx = index * 0x20u + 0x00830bb4u;
        const uint32_t size = GP4_FIELD(uint32_t, c.ebx, 0) * 0x1bu;
        GP4_GLOBAL(uint32_t, 0x00829c40) = size;
        const uint32_t total = GP4_GLOBAL(uint32_t, 0x00830bac);
        const uint32_t first = GP4_GLOBAL(uint32_t, 0x00829c3c);
        uint32_t left = total - first - 1u;
        c.eax = left;
        if (left != 0u) {
            c.ebp = left;
            do {
                c.ebx += 0x20u;
                c.esi = GP4_FIELD(uint32_t, c.ebx, 0x1c);
                c.edi = GP4_GLOBAL(uint32_t, 0x006975cc);
                c.eax = GP4_FIELD(uint32_t, c.ebx, 0) * 0x1bu;
                c.ecx = c.eax;
                read_block(c);
                if ((c.eflags & gp4::CF) != 0u) {
                    ok = false;
                    break;
                }
                c.edi = GP4_FIELD(uint32_t, c.ebx, 0x1c) - GP4_GLOBAL(uint32_t, 0x00829c40);
                GP4_FIELD(uint32_t, c.ebx, 0x1c) = c.edi;
                c.esi = GP4_GLOBAL(uint32_t, 0x006975cc);
                c.eax = GP4_FIELD(uint32_t, c.ebx, 0) * 0x1bu;
                c.ecx = c.eax;
                write_block(c);
                if ((c.eflags & gp4::CF) != 0u) {
                    ok = false;
                    break;
                }
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.ebp, c.eflags));
                --c.ebp;
            } while (c.ebp != 0u);
        }
        if (ok) {
            const uint32_t total2 = GP4_GLOBAL(uint32_t, 0x00830bac);
            const uint32_t first2 = GP4_GLOBAL(uint32_t, 0x00829c3c);
            left = total2 - first2 - 1u;
            c.eax = left;
            if (left != 0u) {
                c.ecx = left * 0x20u;
                c.eax = GP4_GLOBAL(uint32_t, 0x00829c3c) * 0x20u + 0x00830bb4u;
                c.edi = c.eax;
                c.esi = c.edi + 0x20u;
                copy_bytes(c);
            }
            const uint32_t reduced = GP4_GLOBAL(uint32_t, 0x00829bac);
            const uint32_t removed = GP4_GLOBAL(uint32_t, 0x00829c40);
            const uint32_t carry = gp4::flags::sub32(reduced, removed);
            c.eax = reduced - removed;
            GP4_GLOBAL(uint32_t, 0x00829bac) = c.eax;
            const uint32_t before = GP4_GLOBAL(uint32_t, 0x00830bac);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(before, carry));
            GP4_GLOBAL(uint32_t, 0x00830bac) = before - 1u;
            close_file(c);
            rebuild_list(c);
        }
    }
    if (!ok) {
        close_file(c);
        reset_mode(c);
    }
    *r = c;
}
GP4_IMPL(0x00538019, FUN_00538019, "regs(eax:u32[0..40]) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=fh_0081ea28+sort_00542224+sortkeys_005421e5+recs_005438a0+cur_00543942+dl_005420a8; gfields={0x00829ba3:u8{=0,2}, 0x00830bac:u32[0..40], 0x00830bb4*40/0x20:u32[0..3], 0x00830bb8*40/0x20:u32, 0x00830bbc*40/0x20:u32, 0x00830bc0*40/0x20:u32, 0x00830bc4*40/0x20:u32, 0x00830bc8*40/0x20:u32, 0x00830bcc*40/0x20:u32, 0x00830bd0*40/0x20:u32{=0,1,2,0x10,0x40,0x100}, 0x006975cc:u32{=0x00a06000}, 0x0081ea2c:u8{=0,0xff}, 0x00829bc4:u32{=0,1,0xffffffff}, 0x00829bcc:u32[0..7], 0x00829bd0:u32[0..7], 0x00835846*8/4:ptr[0x40]:u8{=0,0x11,0x20,0x41,0xff}}")
