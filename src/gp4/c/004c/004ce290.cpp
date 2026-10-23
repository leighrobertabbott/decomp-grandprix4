#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Channel_004ce290 {
    uint32_t* Vtable00;
    uint8_t Unknown04[0xb4];
    uint32_t Valueb8;
    uint8_t Unknownbc[0x44];
};
struct Owner_004ce290 {
    uint8_t Unknown00[0x74];
    uint8_t* Mid74;
};
struct Unknown_004ce290 {
    uint8_t Unknown00[0x58];
    Owner_004ce290* Owner58;
    uint8_t Unknown5c[0x36c];
    uint32_t Saved3c8;
    uint8_t Flag3cc;
    uint8_t Unknown3cd[0x33];
};
#pragma pack(pop)

typedef void(__fastcall* ChannelSlotD8)(Channel_004ce290* self, void* /*edx*/);

// Starts the override: when the flag at +0x3cc is clear and the owner (+0x58) and its object (+0x74)
// exist, takes the channel at +0x238 of that object, remembers its value at +0xb8 in +0x3c8, sets
// channel property 0 to 10000 through FUN_005a9060, calls the channel's virtual slot 0xd8 and sets the
// flag.
// FUNCTION: GP4 0x004ce290
void __fastcall FUN_004ce290(Unknown_004ce290* self, void* /*edx*/) {
    if (self->Flag3cc != 0) {
        return;
    }
    Owner_004ce290* owner = self->Owner58;
    if (owner == nullptr) {
        return;
    }
    uint8_t* mid = owner->Mid74;
    if (mid == nullptr) {
        return;
    }
    Channel_004ce290* channel = *(Channel_004ce290**)(mid + 0x238);
    self->Saved3c8 = channel->Valueb8;
    gp4::thiscall_<0x005a9060, int32_t>(channel, 0u, 10000u);
    ((ChannelSlotD8)channel->Vtable00[0xd8 / 4])(channel, nullptr);
    self->Flag3cc = 1;
}
GP4_IMPL(0x004ce290, FUN_004ce290, "thiscall(ptr[0x3e0]:{0x58:nptr[0x80]:{0x74:nptr[0x240]:{0x238:ptr[0x100]:{0:ptr[0x100]:{0xd8:u32{=0x005a85e0}}, 0xb8:u32}}}, 0x3c8:u32, 0x3cc:u8{0,1,2}}) -> void")
