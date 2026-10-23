#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b1f80_Owner {
    const uint32_t* Vptr00;
};
struct Unknown_005b1f80 {
    uint8_t Unknown00[4];
    Unknown_005b1f80_Owner* Owner04;
    uint8_t Level08;
    uint8_t Unknown09;
    uint16_t Count0a;
    uint32_t* InUse0c;
    uint8_t* Priority10;
    uint16_t Last14;
};
#pragma pack(pop)

typedef void(__thiscall* Unknown_005b1f80_Slot80)(Unknown_005b1f80_Owner* self, uint32_t slot);
typedef void(__thiscall* Unknown_005b1f80_Slot150)(Unknown_005b1f80_Owner* self);

static inline void Owner_Call80(Unknown_005b1f80_Owner* owner, uint32_t slot) {
    reinterpret_cast<Unknown_005b1f80_Slot80>(owner->Vptr00[0x80 / 4])(owner, slot);
}
static inline void Owner_Call150(Unknown_005b1f80_Owner* owner) {
    reinterpret_cast<Unknown_005b1f80_Slot150>(owner->Vptr00[0x150 / 4])(owner);
}

// Allocates one of Count0a slots for the given priority (low byte of the first argument) and writes
// its index to *outIndex (returns 0), or returns 2000 when none can be had. The owner at +4 first gets
// virtual 0x150. Search order (each scan starts after the last slot +0x14, wrapping): a slot whose
// in-use dword (+0xc) is 0; then, repeated (Level08 - priority) times, a slot the owner reports idle
// through 0x005b21f0 (virtual 0x130) - stopped first through virtual 0x80 when in use, then virtual
// 0x80 and 0x150 again; finally the slot with the highest priority byte (+0x10) above the request.
// The chosen slot is marked in use, gets the priority and becomes the last slot (`ret 8`).
// FUNCTION: GP4 0x005b1f80
int32_t __fastcall FUN_005b1f80(Unknown_005b1f80* self, void* /*edx*/, uint32_t priorityArg, uint16_t* outIndex) {
    const uint8_t priority = static_cast<uint8_t>(priorityArg);
    if (self->Owner04 != nullptr) {
        Owner_Call150(self->Owner04);
    }

    uint32_t count = self->Count0a;
    if (count != 0u) {
        uint32_t* inUse = self->InUse0c;
        const uint32_t last = self->Last14;
        uint16_t i = 0;
        do {
            const int32_t slot = static_cast<int32_t>(static_cast<uint32_t>(i) + last + 1u) % static_cast<int32_t>(count);
            const uint32_t k = static_cast<uint32_t>(slot) & 0xffffu;
            if (inUse[k] == 0u) {
                inUse[k] = 1u;
                self->Priority10[k] = priority;
                *outIndex = static_cast<uint16_t>(slot);
                self->Last14 = static_cast<uint16_t>(slot);
                return 0;
            }
            ++i;
        } while (i < static_cast<uint16_t>(count));
    }

    uint8_t level = self->Level08;
    if (level > priority) {
        do {
            uint16_t j = 0;
            if (static_cast<uint16_t>(count) != 0u) {
                do {
                    const int32_t slot = static_cast<int32_t>(static_cast<uint32_t>(self->Last14) + j + 1u) %
                                         static_cast<int32_t>(count & 0xffffu);
                    if (gp4::thiscall_<0x005b21f0, uint32_t>(self, static_cast<uint32_t>(slot)) == 0u) {
                        const uint32_t k = static_cast<uint32_t>(slot) & 0xffffu;
                        if (self->InUse0c[k] != 0u) {
                            Owner_Call80(self->Owner04, static_cast<uint32_t>(slot));
                        }
                        self->InUse0c[k] = 1u;
                        self->Priority10[k] = priority;
                        *outIndex = static_cast<uint16_t>(slot);
                        Unknown_005b1f80_Owner* owner = self->Owner04;
                        self->Last14 = static_cast<uint16_t>(slot);
                        if (owner != nullptr) {
                            Owner_Call80(self->Owner04, static_cast<uint32_t>(slot));
                            Owner_Call150(self->Owner04);
                        }
                        return 0;
                    }
                    count = self->Count0a;
                    ++j;
                } while (j < static_cast<uint16_t>(count));
            }
            --level;
        } while (level > priority);
    }

    const uint32_t total = self->Count0a;
    if (total != 0u) {
        uint8_t best = 0;
        bool found = false;
        uint32_t bestSlot = 0;
        uint32_t n = static_cast<uint32_t>(self->Last14) + 1u;
        uint32_t left = total;
        do {
            const int32_t slot = static_cast<int32_t>(n) % static_cast<int32_t>(total);
            const uint8_t value = self->Priority10[static_cast<uint32_t>(slot) & 0xffffu];
            if (value > priority && value > best) {
                bestSlot = static_cast<uint32_t>(slot);
                best = value;
                found = true;
            }
            ++n;
            --left;
        } while (left != 0u);
        if (found) {
            const uint32_t k = bestSlot & 0xffffu;
            self->InUse0c[k] = 1u;
            self->Priority10[k] = priority;
            *outIndex = static_cast<uint16_t>(bestSlot);
            self->Last14 = static_cast<uint16_t>(bestSlot);
            return 0;
        }
    }
    return 2000;
}
GP4_IMPL(0x005b1f80, FUN_005b1f80, "thiscall(ptr[0x18]:{4:ptr[0x270]:{0:ptr[0x200]:{0x80:u32{=0x004cb0f0}, 0x130:u32{=0x005adbd0}, 0x150:u32{=0x0047ddd0}}, 0xbc:f32, 0x25c:ptr[0x40]:{0*16/4:nptr[16]:com=IDirectSoundBuffer}}, 8:u8{=0,1,2,3,5}, 0xa:u16{=0,1,2,3,5,8}, 0xc:ptr[0x40]:u32{=0,1,1,1}, 0x10:ptr[0x10]:u8{=0,1,2,3,4,5}, 0x14:u16{=0,1,2,7,0xffff}}, u32{=0,1,2,3,4,0x105}, ptr[4]:bytes) -> i32")
