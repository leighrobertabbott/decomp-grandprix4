#include <gp4/gp4.h>

// A car record (array at 0x66fef0); only the fields used here are named.
struct Unknown_004362cd_Car {
    uint8_t Unknown00[0x414];
    uint8_t Flags414;
};

static inline uint32_t setLow16(uint32_t full, uint32_t low) {
    return (full & 0xffff0000u) | (low & 0xffffu);
}

static inline const Unknown_004362cd_Car* carAt(uint32_t address) {
    return reinterpret_cast<const Unknown_004362cd_Car*>(static_cast<uintptr_t>(address));
}

// The car record named by the sign-extended word at `list` (a byte offset into the car array).
static __declspec(noinline) uint32_t carOfWord(uint32_t list) {
    return 0x0066fef0u + static_cast<uint32_t>(static_cast<int32_t>(GP4_FIELD(int16_t, list, 0)));
}

// FUNCTION: GP4 0x004362cd
// One simulation frame. Prepares the frame (0x433faa, 0x4159e3, 0x4188c2, 0x42504d, 0x42506e); in
// the network mode ([0x007ab020] == 2) 0x445c3c may end the session early (CF), else 0x446012 runs
// and the frame loop repeats while the network byte [0x0062f8f9] stays 0xff. A frame clears
// [0x006f2f67], runs 0x43c235 / 0x434e54, marks [0x0066fe38] = 0x80, runs 0x4346f5 and clears
// [0x0062f8f0]. In the network mode the cars of the order list 0x0066fe3c..[0x006043f8] with bit 6
// of byte +0x414 are stepped by 0x435b61 (the three words 0x0066d8be/c0/c2 are saved around the
// pass) and 0x445d60 pumps the packets. Then every listed car (without bit 7 of +0x414 in the
// network mode) is stepped by 0x435b61, 0x4362a9 runs, 0x443d5e follows when [0x0062f8f0] is set,
// and the per-frame systems 0x435280, 0x43123e, 0x4250a1, 0x424814, 0x424e7f, 0x43a024, 0x43ad95,
// 0x438bd5, 0x42506e, 0x418d27, 0x43530b, 0x40c658, 0x41a2b2, 0x40f5f3, 0x443393 and 0x401462 (three
// times) run; the frame counter [0x0063b830] is incremented. The network mode ends with 0x446058;
// 0x51f1f7 and 0x436458 close every frame. Registers are threaded through the callees.
void __cdecl FUN_004362cd(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    gp4::call_regs(0x00433faa, c);
    gp4::call_regs(0x004159e3, c);
    gp4::call_regs(0x004188c2, c);
    gp4::call_regs(0x0042504d, c);
    gp4::call_regs(0x0042506e, c);

    bool skipFrame = false;
    if (GP4_GLOBAL(uint8_t, 0x007ab020) == 2) {
        gp4::call_regs(0x00445c3c, c);
        if ((c.eflags & 1u) != 0u) {
            skipFrame = true;
        } else {
            gp4::call_regs(0x00446012, c);
        }
    }

    while (!skipFrame) {
        GP4_GLOBAL(uint8_t, 0x006f2f67) = 0;
        gp4::call_regs(0x0043c235, c);
        gp4::call_regs(0x00434e54, c);
        GP4_GLOBAL(uint8_t, 0x0066fe38) = 0x80;
        gp4::call_regs(0x004346f5, c);
        GP4_GLOBAL(uint8_t, 0x0062f8f0) = 0;

        if (GP4_GLOBAL(uint8_t, 0x007ab020) == 2) {
            const uint32_t savedX = setLow16(c.eax, GP4_GLOBAL(uint16_t, 0x0066d8be));
            const uint32_t savedY = setLow16(c.eax, GP4_GLOBAL(uint16_t, 0x0066d8c0));
            const uint32_t savedZ = setLow16(c.eax, GP4_GLOBAL(uint16_t, 0x0066d8c2));
            c.ebx = 0x0066fe3cu;
            do {
                c.esi = carOfWord(c.ebx);
                c.ebx += 2u;
                const uint32_t listCursor = c.ebx;
                if ((carAt(c.esi)->Flags414 & 0x40u) != 0u) {
                    gp4::call_regs(0x00435b61, c);
                }
                c.ebx = listCursor;
            } while (c.ebx != GP4_GLOBAL(uint32_t, 0x006043f8));
            GP4_GLOBAL(uint16_t, 0x0066d8c2) = static_cast<uint16_t>(savedZ);
            GP4_GLOBAL(uint16_t, 0x0066d8c0) = static_cast<uint16_t>(savedY);
            GP4_GLOBAL(uint16_t, 0x0066d8be) = static_cast<uint16_t>(savedX);
            c.eax = savedX;
            gp4::call_regs(0x00445d60, c);
        }

        c.ebx = 0x0066fe3cu;
        do {
            c.esi = carOfWord(c.ebx);
            c.ebx += 2u;
            const uint32_t listCursor = c.ebx;
            if (GP4_GLOBAL(uint8_t, 0x007ab020) != 2 || (carAt(c.esi)->Flags414 & 0x80u) == 0u) {
                gp4::call_regs(0x00435b61, c);
            }
            c.ebx = listCursor;
        } while (c.ebx != GP4_GLOBAL(uint32_t, 0x006043f8));

        gp4::call_regs(0x004362a9, c);
        if (GP4_GLOBAL(uint8_t, 0x0062f8f0) != 0) {
            gp4::call_regs(0x00443d5e, c);
        }
        gp4::call_regs(0x00435280, c);
        gp4::call_regs(0x0043123e, c);
        gp4::call_regs(0x004250a1, c);
        gp4::call_regs(0x00424814, c);
        gp4::call_regs(0x00424e7f, c);
        gp4::call_regs(0x0043a024, c);
        gp4::call_regs(0x0043ad95, c);
        gp4::call_regs(0x00438bd5, c);
        gp4::call_regs(0x0042506e, c);
        gp4::call_regs(0x00418d27, c);
        gp4::call_regs(0x0043530b, c);
        gp4::call_regs(0x0040c658, c);
        gp4::call_regs(0x0041a2b2, c);
        gp4::call_regs(0x0040f5f3, c);
        gp4::call_regs(0x00443393, c);
        gp4::call_regs(0x00401462, c);
        gp4::call_regs(0x00401462, c);
        gp4::call_regs(0x00401462, c);
        GP4_GLOBAL(uint32_t, 0x0063b830) += 1u;

        if (GP4_GLOBAL(uint8_t, 0x007ab020) != 2 || GP4_GLOBAL(uint8_t, 0x0062f8f9) != 0xff) {
            break;
        }
    }

    if (GP4_GLOBAL(uint8_t, 0x007ab020) == 2) {
        gp4::call_regs(0x00446058, c);
    }
    gp4::call_regs(0x0051f1f7, c);
    gp4::call_regs(0x00436458, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = (r->eflags & ~0x8d5u) | (c.eflags & 0x8d5u);
}
GP4_IMPL(0x004362cd, FUN_004362cd, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=cars_0066fef0")
