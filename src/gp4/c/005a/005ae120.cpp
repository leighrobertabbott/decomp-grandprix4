#include <gp4/gp4.h>
#include <gp4/dsound.h>

// IKsPropertySet (dsound.h): QueryInterface, AddRef, Release, Get, Set (+0x10), QuerySupport (+0x14).
struct IKsPropertySet_005ae120 : IUnknown_ {
    virtual HRESULT_ __stdcall Get(const GUID_* set, uint32_t id, void* instance, uint32_t instanceLength, void* data,
                                   uint32_t dataLength, uint32_t* returned) = 0;
    virtual HRESULT_ __stdcall Set(const GUID_* set, uint32_t id, void* instance, uint32_t instanceLength, void* data,
                                   uint32_t dataLength) = 0;
    virtual HRESULT_ __stdcall QuerySupport(const GUID_* set, uint32_t id, uint32_t* support) = 0;
};

#pragma pack(push, 1)
struct Sound_005ae120 {
    uint8_t Unknown000[0x274];
    uint8_t Flag274;
    uint8_t Unknown275[0x284 - 0x275];
    IKsPropertySet_005ae120* PropertySet284;
    uint8_t Unknown288;
    uint8_t PropertySupported289;
};
#pragma pack(pop)

// Sets property id 10 of the property set 0x005fbb20 to the 32-bit argument (passed by address, 4 bytes)
// through the IKsPropertySet at +0x284. Returns 1 when the sound is disabled (+0x274 == 0), has no
// property set (+0x284 == 0) or does not support it (+0x289 == 0); otherwise 1 when the Set call returns
// non-zero and 0 when it returns S_OK.
// FUNCTION: GP4 0x005ae120
int32_t __fastcall FUN_005ae120(Sound_005ae120* self, void* /*edx*/, int32_t value) {
    if (self->Flag274 == 0) return 1;
    if (self->PropertySet284 == nullptr) return 1;
    if (self->PropertySupported289 == 0) return 1;
    return self->PropertySet284->Set(GP4_ARRAY(const GUID_, 0x005fbb20), 10, nullptr, 0, &value, 4) != 0;
}
GP4_IMPL(0x005ae120, FUN_005ae120, "thiscall(ptr[0x290]:{0x274:u8{=0,1}, 0x284:nptr[0x40]:{0:ptr[0x40]:{0x10:u32{=0x005a82e0}}}, 0x289:u8{=0,1}}, i32) -> i32")
