#include <gp4/gp4.h>
#include <gp4/dsound.h>

// IKsPropertySet (dsound.h): QueryInterface, AddRef, Release, Get, Set (+0x10), QuerySupport (+0x14).
struct IKsPropertySet_005adde0 : IUnknown_ {
    virtual HRESULT_ __stdcall Get(const GUID_* set, uint32_t id, void* instance, uint32_t instanceLength, void* data,
                                   uint32_t dataLength, uint32_t* returned) = 0;
    virtual HRESULT_ __stdcall Set(const GUID_* set, uint32_t id, void* instance, uint32_t instanceLength, void* data,
                                   uint32_t dataLength) = 0;
};

#pragma pack(push, 1)
struct Sound_005adde0 {
    uint8_t Unknown000[0x274];
    uint8_t Flag274;
    uint8_t Unknown275[0xf];
    IKsPropertySet_005adde0* PropertySet284;
    uint8_t Flag288;
    uint8_t PropertySupported289;
};
#pragma pack(pop)

// Sets property id 9 of the property set 0x005fbb20 to the negated argument dword (passed by address,
// 4 bytes) on the 3D-buffer property set at +0x284 (the sibling of 0x005adec0, which sets id 8 to the
// argument itself). Reports success (1) when the object is not in use (+0x274 clear), has no property
// set, or the property is unsupported (+0x289 clear); otherwise returns whether the call returned a
// non-zero HRESULT.
// FUNCTION: GP4 0x005adde0
int32_t __fastcall FUN_005adde0(Sound_005adde0* self, void* /*edx*/, int32_t value) {
    if (self->Flag274 == 0) {
        return 1;
    }
    IKsPropertySet_005adde0* propertySet = self->PropertySet284;
    if (propertySet == nullptr) {
        return 1;
    }
    if (self->PropertySupported289 == 0) {
        return 1;
    }
    value = -value;
    HRESULT_ hr = propertySet->Set(GP4_ARRAY(const GUID_, 0x005fbb20), 9, nullptr, 0, &value, 4);
    return hr != 0;
}
GP4_IMPL(0x005adde0, FUN_005adde0, "thiscall(ptr[0x290]:{0x274:u8{=0,1}, 0x284:nptr[0x40]:{0:ptr[0x40]:{0x10:u32{=0x005a82e0}}}, 0x289:u8{=0,1}}, i32) -> i32")
