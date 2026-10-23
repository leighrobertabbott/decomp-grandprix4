#include <gp4/gp4.h>
#include <gp4/flags.h>

// Inserts the key string at esi (ebp bytes are compared) into the binary tree of keys. A key is
// identified by the address of its string; its tree record is found as in the sibling routines: an
// index below the signed base [0x00829710] is the static head record 0x00829700, otherwise record
// ((index - base) & 0x1fff) of the 16-byte table [0x00829278] (dword +0 the parent key, +4 the lower
// child, +8 the higher child, -2 = none). The walk starts at the head's +8 link [0x00829708]; each
// step compares the key with the string at the current index (repe cmpsb): lower goes to the +4
// child, higher to the +8 child, and an empty child link is filled with esi, whose own record gets
// {parent, -2, -2}. Equal keys are handled by 0x00536e63 (eax = the node, edx = esi). eax, ebx and edx
// are clobbered (ecx and edi are saved), the flags are those of the last flag writer.

// Record of a key index: below the signed base the static head record.
static __declspec(noinline) uint32_t record_address(uint32_t index) {
    if (static_cast<int32_t>(index) < static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x00829710))) {
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(uint8_t, 0x00829700)));
    }
    return (((index - GP4_GLOBAL(uint32_t, 0x00829710)) & 0x1fffu) << 4) + GP4_GLOBAL(uint32_t, 0x00829278);
}

// Flags left by the lookup sequence `sub r,[base]; jl s; and; shl 4; add r,[table]`.
static __declspec(noinline) uint32_t lookup_flags(uint32_t index) {
    const uint32_t base = GP4_GLOBAL(uint32_t, 0x00829710);
    if (static_cast<int32_t>(index) < static_cast<int32_t>(base)) {
        return gp4::flags::sub32(index, base);
    }
    const uint32_t scaled = ((index - base) & 0x1fffu) << 4;
    return gp4::flags::add32(scaled, GP4_GLOBAL(uint32_t, 0x00829278));
}

// FUNCTION: GP4 0x00536ce9
void __cdecl FUN_00536ce9(gp4::Regs* r) {
    const uint32_t key = r->esi;
    const uint32_t count = r->ebp;
    const uint32_t step = ((r->eflags & 0x400u) != 0u) ? 0xffffffffu : 1u;

    uint32_t index = GP4_GLOBAL(uint32_t, 0x00829708);
    uint32_t node;
    uint32_t flags;

    for (;;) {
        node = record_address(index);
        flags = lookup_flags(index);

        // repe cmpsb: the flags are those of the last byte compared (unchanged for a zero count)
        uint32_t left = count;
        uint32_t a = key;
        uint32_t b = index;
        while (left != 0u) {
            const uint8_t x = GP4_FIELD(uint8_t, a, 0);
            const uint8_t y = GP4_FIELD(uint8_t, b, 0);
            flags = gp4::flags::sub8(x, y);
            --left;
            a += step;
            b += step;
            if (x != y) {
                break;
            }
        }

        uint32_t offset;
        if ((flags & gp4::flags::CF) != 0u) {
            offset = 4u;
        } else if ((flags & gp4::flags::ZF) == 0u) {
            offset = 8u;
        } else {
            // equal: 0x00536e63 with eax = the node index, edx = the key
            gp4::Regs c = *r;
            c.st_in = 0;
            c.st_out = 0;
            c.st_xin_mask = 0;
            c.st_xout_mask = 0;
            c.eax = index;
            c.ebx = node;
            c.ecx = 0u;
            c.edx = key;
            c.edi = index;
            c.eflags = gp4::flags::merge(c.eflags, flags);
            gp4::call_regs(0x00536e63, c);
            r->eax = c.eax;
            r->ebx = c.ebx;
            r->edx = c.edx;
            r->eflags = gp4::flags::merge(r->eflags, c.eflags);
            return;
        }

        const uint32_t previous = index;
        const uint32_t parent = node;
        index = GP4_FIELD(uint32_t, parent, offset);
        flags = gp4::flags::sub32(index, 0xfffffffeu);
        if (index != 0xfffffffeu) {
            continue;
        }

        GP4_FIELD(uint32_t, parent, offset) = key;
        const uint32_t record = record_address(key);
        flags = lookup_flags(key);
        GP4_FIELD(uint32_t, record, 0) = previous;
        GP4_FIELD(uint32_t, record, 4) = 0xfffffffeu;
        GP4_FIELD(uint32_t, record, 8) = 0xfffffffeu;

        r->eax = record;
        r->ebx = parent;
        r->edx = parent;
        r->eflags = gp4::flags::merge(r->eflags, flags);
        return;
    }
}
GP4_IMPL(0x00536ce9, FUN_00536ce9, "regs(esi:u32{=0x823104,0x823118}, ebp:u32[0..3]) -> (eax, ebx, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00823100*4/1:u8{=0x43}, 0x00823104*32/1:u8{=0x41,0x42}, 0x00829708:u32{=0x823108,0x823108,0x823100}, 0x00829704:u32{=0xfffffffe}, 0x00829710:u32{=0x823108}, 0x00829278:ptr[0x20000]:{4:u32{=0xfffffffe,0xfffffffe,0x823110,0x823100}, 8:u32{=0xfffffffe,0xfffffffe,0x823110}, 0x84:u32{=0xfffffffe,0x823100}, 0x88:u32{=0xfffffffe}}}")
