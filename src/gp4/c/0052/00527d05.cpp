#include <gp4/gp4.h>
#include <gp4/flags.h>

// Opens "bitmaps\gp2000v1.bin" for reading. eax = 1 goes to the drive/directory selector 0x005367d8
// (guarded by the re-entrancy counter [0x0081ea40], which is raised around the call) or, when the counter
// is already nonzero, to 0x005367b9. CreateFileA(name, GENERIC_READ, 0, NULL, OPEN_EXISTING,
// FILE_ATTRIBUTE_NORMAL, NULL) runs through the thunk 0x005a48b8 with ebx/ecx/edx saved around it. A
// handle other than -1 goes to [0x0081ea28] with the open flag [0x0081ea2c] = 0xff and the routine returns
// CF clear (clc); failure returns CF set (stc). eax is the handle; the other flags are those of
// `cmp eax, -1`.
// FUNCTION: GP4 0x00527d05
void __cdecl FUN_00527d05(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = 1u;
    const uint32_t busy = GP4_GLOBAL(uint32_t, 0x0081ea40);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(busy, 0u));
    if (busy == 0u) {
        const uint32_t before = GP4_GLOBAL(uint32_t, 0x0081ea40);
        GP4_GLOBAL(uint32_t, 0x0081ea40) = before + 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(before, c.eflags));
        gp4::call_regs(0x005367d8, c);
        const uint32_t raised = GP4_GLOBAL(uint32_t, 0x0081ea40);
        GP4_GLOBAL(uint32_t, 0x0081ea40) = raised - 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(raised, c.eflags));
    } else {
        gp4::call_regs(0x005367b9, c);
    }

    const uint32_t ebx0 = c.ebx;
    const uint32_t ecx0 = c.ecx;
    const uint32_t edx0 = c.edx;
    const uint32_t openArgs[7] = {static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(const char, 0x008174a4))),
                                  0x80000000u, 0u, 0u, 3u, 0x80u, 0u};
    gp4::call_regs_stdcall(0x005a48b8, c, openArgs);
    c.ebx = ebx0;
    c.ecx = ecx0;
    c.edx = edx0;

    const uint32_t cmpFlags = gp4::flags::sub32(c.eax, 0xffffffffu);
    if (c.eax != 0xffffffffu) {
        GP4_GLOBAL(uint32_t, 0x0081ea28) = c.eax;
        GP4_GLOBAL(uint8_t, 0x0081ea2c) = 0xffu;
        c.eflags = gp4::flags::merge(c.eflags, cmpFlags & ~gp4::CF);
    } else {
        c.eflags = gp4::flags::merge(c.eflags, cmpFlags | gp4::CF);
    }

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00527d05, FUN_00527d05, "regs(ecx:u32, edx:u32) -> (eax, ecx, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0081ea40:u32{=0,0,1}, 0x007aafd3:u8{=0,1,2}, 0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x008293ec:u32{=0xffffffff,0,1}, 0x008293f4:u32[0..0x3ff], 0x008293f8:u32[0..0x3ff], 0x0081ea08*26/1:u8{=0,1,2,3,4,6,7,8,9,10,11,12,13,14,15,5}}")
