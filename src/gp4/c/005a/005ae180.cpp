#include <gp4/gp4.h>

#pragma pack(push, 1)
struct PropertySet_005ae180 { const uint32_t* Vtable00; };
struct Unknown_005ae180 {
    uint8_t Unknown00[0x274];
    uint8_t Flag274;
    uint8_t Unknown275[0xf];
    PropertySet_005ae180* PropertySet284;
    uint8_t Unknown288;
    uint8_t Flag289;
};
#pragma pack(pop)

typedef int32_t(__stdcall* PropSetSet_t)(PropertySet_005ae180* self, const void* guid, uint32_t propId,
                                         void* instance, uint32_t instanceSize, void* data, uint32_t dataSize);

// Sends the 4-byte argument to the property set object at +0x284 (IKsPropertySet::Set, vtable slot 0x10,
// property 0xd of the set 0x005fbb20) when the flags at +0x274 and +0x289 are set and the object exists.
// Returns true when there is nothing to send or the call returns nonzero.
// FUNCTION: GP4 0x005ae180
int32_t __fastcall FUN_005ae180(Unknown_005ae180* self, void* /*edx*/, int32_t value) {
    if (self->Flag274 == 0) {
        return 1;
    }
    PropertySet_005ae180* propertySet = self->PropertySet284;
    if (propertySet == nullptr) {
        return 1;
    }
    if (self->Flag289 == 0) {
        return 1;
    }
    PropSetSet_t set = reinterpret_cast<PropSetSet_t>(propertySet->Vtable00[0x10 / 4]);
    int32_t result = set(propertySet, reinterpret_cast<const void*>(0x005fbb20), 0xdu, nullptr, 0u, &value, 4u);
    return result != 0;
}
GP4_IMPL(0x005ae180, FUN_005ae180, "thiscall(ptr[0x300]:{0x274:u8{=0,1,1}, 0x284:nptr[0x20]:{0:ptr[0x40]:{0x10:u32{=0x005a82e0}}}, 0x289:u8{=0,1,1}}, i32) -> i32")
