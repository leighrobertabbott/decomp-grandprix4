#include <gp4/gp4.h>
#include <gp4/flags.h>

// Input handler of a car-slot toggle item (ebx = the slot's state byte inside the table at 0x007c2a48, esi = the
// item) keyed by the command in edx. Command 1 only refreshes the item mark (the block at 0x0052d3ef below); command
// 2 toggles the slot. With [0x007ab020] clear, the byte [ebx] changes by the mode bytes: [0x007aafd3] clear
// clears bit 6 and flips bit 7; otherwise the key 0x80 (0xc0 when [0x007ab1a0] is clear) is applied with xor when
// the top two bits of [ebx] are clear or equal to it. With [0x007ab020] set the slot is looked up through 0x00541d8d
// (eax = [0x00b1bb40]) and checked against the key byte [ecx + 0x007c2a1c] (0xff accepts anything): when the
// check 0x00541a0a passes and bit 7 of [ebx] is clear the new key byte is created by 0x00540698, stored and
// the slot is set; the packet sender 0x005403ca then runs with al = 1 (al = 5 and ebx = [0x00ae6b64] when
// 0x00541a0a fails and bit 7 is clear). The non-skipped paths refresh the menu (0x0052d30a, 0x0052d57f). Every
// command 2 path ends by clearing bit 7 of the item byte +0x1f and setting it again when [ebx] has bit 7 or 6 set.
// Commands 5 and 6 clear the dword [0x0082fd88]; edx comes back 0.
// FUNCTION: GP4 0x0052d311
void __cdecl FUN_0052d311(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t command = c.edx;
    uint32_t arith;

    if (command == 1u) {
        arith = gp4::flags::sub32(command, 1u);
        c.eflags = gp4::flags::merge(c.eflags, arith);
    } else if (command == 2u) {
        arith = gp4::flags::sub32(command, 1u);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(command, 2u));

        const uint8_t armed = GP4_GLOBAL(uint8_t, 0x007ab020);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(armed, 0u));

        bool refresh = false;
        if (armed != 0u) {
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.ebx, 0x007c2a48u));
            c.ecx = c.ebx - 0x007c2a48u;
            c.eax = GP4_GLOBAL(uint32_t, 0x00b1bb40);
            gp4::call_regs(0x00541d8d, c);

            const uint8_t key = GP4_GLOBAL(uint8_t, 0x007c2a1c + c.ecx);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(key, 0xffu));
            bool carryOn = true;
            if (key != 0xffu) {
                const uint8_t slot = static_cast<uint8_t>(c.eax);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(slot, key));
                carryOn = (slot == key);
            }
            if (carryOn) {
                gp4::call_regs(0x00541a0a, c);
                uint8_t* cell = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.ebx));
                const bool zero = (c.eflags & gp4::flags::ZF) != 0u;
                const uint8_t setBit = static_cast<uint8_t>(*cell & 0x80u);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(setBit));
                if (zero) {
                    if (setBit == 0u) {
                        gp4::call_regs(0x00540698, c);
                        cell = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.ebx));
                        const uint8_t marked = static_cast<uint8_t>(*cell | 0x80u);
                        *cell = marked;
                        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(marked));
                        GP4_GLOBAL(uint8_t, 0x007c2a1c + c.ecx) = static_cast<uint8_t>(c.eax);
                    }
                    gp4::Regs t = c;
                    t.eax = (t.eax & 0xffffff00u) | 1u;
                    t.ebx = 0u;
                    t.edx = 0u;
                    gp4::call_regs(0x005403ca, t);
                    c.eflags = t.eflags;
                    refresh = true;
                } else if (setBit == 0u) {
                    gp4::Regs t = c;
                    t.eax = (t.eax & 0xffffff00u) | 5u;
                    t.ebx = GP4_GLOBAL(uint32_t, 0x00ae6b64);
                    t.edx = 0u;
                    gp4::call_regs(0x005403ca, t);
                    c.eflags = t.eflags;
                }
            }
        } else {
            uint8_t* cell = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.ebx));
            const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0u));
            refresh = true;
            if (mode == 0u) {
                const uint8_t cleared = static_cast<uint8_t>(*cell & 0xbfu);
                *cell = cleared;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(cleared));
                const uint8_t flipped = static_cast<uint8_t>(cleared ^ 0x80u);
                *cell = flipped;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(flipped));
            } else {
                const uint8_t wide = GP4_GLOBAL(uint8_t, 0x007ab1a0);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(wide, 0u));
                const uint8_t keyBits = (wide != 0u) ? 0x80u : 0xc0u;
                const uint8_t top = static_cast<uint8_t>(*cell & 0xc0u);
                c.eax = (c.eax & 0xffff0000u) | (static_cast<uint32_t>(top) << 8) | keyBits;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(top));
                bool apply = true;
                if (top != 0u) {
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(top, keyBits));
                    apply = (top == keyBits);
                }
                if (apply) {
                    const uint8_t toggled = static_cast<uint8_t>(*cell ^ keyBits);
                    *cell = toggled;
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(toggled));
                }
            }
        }

        if (refresh) {
            gp4::call_regs(0x0052d30a, c);
            gp4::call_regs(0x0052d57f, c);
        }
    } else {
        if (command == 5u) {
            arith = gp4::flags::sub32(command, 5u);
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        } else if (command == 6u) {
            arith = gp4::flags::sub32(command, 6u);
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        } else {
            arith = gp4::flags::sub32(command, 6u);
        }
        c.eflags = gp4::flags::merge(c.eflags, arith);
        c.edx = 0u;
        *r = c;
        return;
    }

    if (command == 1u || command == 2u) {
        uint8_t* item = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.esi));
        const uint8_t* cell = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(c.ebx));
        const uint8_t low = static_cast<uint8_t>(item[0x1f] & 0x7fu);
        item[0x1f] = low;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(low));
        const uint8_t bits = static_cast<uint8_t>(*cell & 0xc0u);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits));
        if (bits != 0u) {
            const uint8_t marked = static_cast<uint8_t>(item[0x1f] | 0x80u);
            item[0x1f] = marked;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(marked));
        }
    }
    c.edx = 0u;
    *r = c;
}
GP4_IMPL(0x0052d311, FUN_0052d311, "regs(eax:u32, ebx:rec[0x007c2a48,1,0..21], ecx:u32, edx:u32{=2,2,2,2,2,1,5,6,0,3}, esi:ptr[0x40]:bytes, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=menu_0052d57f+pkt_00830010+blocks_0054045b+drv22_0052d402+keys_007c2a1c+slots_00541d5a; gfields={0x007c2a1c*22/1:u8{=0xff,0,1,2,3,0,1,0xff}, 0x00b1bb40:u32{=0,1,5,0x1f1f,0xffffffff}, 0x00ae6b64:u32{=0,1,5,0x1f1f,0xffffffff}, 0x007ab020:u8{=0,1}, 0x007aafd3:u8{=0,1}, 0x007ab1a0:u8{=0,1}}")
