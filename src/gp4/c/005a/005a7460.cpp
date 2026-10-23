#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a7460_Table { uint8_t Unknown00[0x1c]; uint8_t Bank1c; };
struct Unknown_005a7460_Driver {
    const uint32_t* Vptr00;
    uint8_t Unknown04[0xc];
    Unknown_005a7460_Table* Table10;
};
struct Unknown_005a7460_Sound {
    uint8_t Unknown00[0x1c];
    Unknown_005a7460_Driver* Driver1c;
    uint8_t Unknown20[0x6c];
    uint8_t Listener8c;
};
struct Unknown_005a7460 { uint32_t Unknown00; void* Manager04; };
#pragma pack(pop)

typedef int32_t (__thiscall* Unknown_005a7460_Query)(Unknown_005a7460_Driver*, uint32_t, uint32_t*);

// FUNCTION: GP4 0x005a7460
int32_t __fastcall FUN_005a7460(Unknown_005a7460* self, void* /*edx*/, uint32_t index, uint32_t value) {
    if (self->Manager04 == nullptr) {
        return 0x1b59;
    }
    const uint32_t savedIndex = index;
    Unknown_005a7460_Sound* sound = gp4::thiscall_<0x005b1b70, Unknown_005a7460_Sound*>(self->Manager04, index);
    if (sound == nullptr) {
        return 7000;
    }
    Unknown_005a7460_Driver* driver = sound->Driver1c;
    if (driver != nullptr && driver->Table10 != nullptr) {
        Unknown_005a7460_Table* table = driver->Table10;
        const uint8_t oldBank = table->Bank1c;
        uint8_t bank = oldBank;
        index = (index & 0xffffff00u) | sound->Listener8c;
        if (sound->Listener8c != 0xff) {
            Unknown_005a7460_Query query = reinterpret_cast<Unknown_005a7460_Query>(driver->Vptr00[0x12c / 4]);
            query(driver, index, &index);
            if ((uint8_t)index != 0xff) {
                bank = (uint8_t)index;
            }
        }
        gp4::thiscall_<0x005aed60, void>(table, (uint32_t)bank);
        value = gp4::thiscall_<0x005aed80, uint32_t>(table, savedIndex & 0xffffu, value & 0xffffu);
        gp4::thiscall_<0x005aed60, void>(table, (uint32_t)oldBank);
    }
    return gp4::thiscall_<0x005aad10, int32_t>(sound, value);
}
GP4_IMPL(0x005a7460, FUN_005a7460, "thiscall(ptr[0x10]:{4:nptr[0x20]:{8:ptr[0x20]:{0:u32{=0x005f9a10}, 6:u16[0..3], 8:ptr[0x10]:{0*4/4:nptr[0xb0]:{0x1c:nptr[0x2a0]:{0:u32{=0x005f9eb8}, 0x10:nptr[0x38]:{4:u32{=0,1}, 8:u32[0..4], 0x1c:u8[0..3], 0x20:ptr[0x40]:{0*4/0x10:ptr[0x14]:{0*4/5:u8, 2*4/5:u8{=0,1,2,3,255}, 3*4/5:u8{=0,1}}, 4*4/0x10:ptr[0x10]:{0*4/4:u8, 1*4/4:u8{=0,1,2,3,255}, 2*4/4:u8{=0,1}}, 8*4/0x10:ptr[4]:bytes}, 0x28:ptr[8]:u8{=0,1}, 0x2c:ptr[8]:u8{=0,1}}, 0x4c:u32{=0,1,2}, 0x190*4/1:u8{=0,1,2,3,255}, 0x25c:ptr[0x80]:{0*32/4:nptr[16]:com=IDirectSoundBuffer}}, 0x3b:u8{=0,1}, 0x54:u16[0..31], 0x56:u8{=0,1}, 0x72:u8{=0,1}, 0x76:u8{=0,1}, 0x8c:i8{=-1,0,1,2,3}, 0xa2:u16}}, 0xc:ptr[8]:bytes}}}, u32{=0,1,2,3,4,0x10001,0xffff0003}, u32) -> i32")
