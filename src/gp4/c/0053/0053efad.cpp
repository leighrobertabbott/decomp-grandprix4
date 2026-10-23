#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal/popal routine: looks up the entry for eax with 0x00541d06; when there is one (nonzero) its text (entry + 4)
// is expanded into the scratch buffer 0x00823100 with 0x0054d7c0 and the script text id in ebx is appended with
// 0x0054d798. The check 0x00541a0a then picks the outcome: ZF set shows the buffer with 0x0053eeb7 (eax = [0x00b1bb40],
// bl = 0) and sets the byte [0x0081e4fb] to 0xff; otherwise the packet routine 0x005403ca is run with al = 0xa,
// ebx = [0x00ae6b64], cl = 0 and edx = 0. All registers come back unchanged; the flags are those of the last flag
// writer (the `or eax, eax` of the lookup result, or the callee that ran last), since popal does not restore them.
// FUNCTION: GP4 0x0053efad
void __cdecl FUN_0053efad(gp4::Regs* r) {
    gp4::Regs s = *r;
    s.st_in = 0;
    s.st_out = 0;
    s.st_xin_mask = 0;
    s.st_xout_mask = 0;

    gp4::call_regs(0x00541d06, s);
    s.eflags = gp4::flags::merge(s.eflags, gp4::flags::logic32(s.eax));
    if (s.eax != 0u) {
        s.edi = 0x00823100u;
        s.esi = s.eax + 4u;
        gp4::call_regs(0x0054d7c0, s);
        s.esi = s.ebx;
        gp4::call_regs(0x0054d798, s);
        gp4::call_regs(0x00541a0a, s);
        if ((s.eflags & gp4::flags::ZF) == 0u) {
            s.eax = (s.eax & 0xffffff00u) | 0x0au;
            s.ebx = GP4_GLOBAL(uint32_t, 0x00ae6b64);
            s.ecx = s.ecx & 0xffffff00u;
            s.edx = 0u;
            gp4::call_regs(0x005403ca, s);
        } else {
            s.esi = 0x00823100u;
            s.eax = GP4_GLOBAL(uint32_t, 0x00b1bb40);
            s.ebx = s.ebx & 0xffffff00u;
            gp4::call_regs(0x0053eeb7, s);
            GP4_GLOBAL(uint8_t, 0x0081e4fb) = 0xffu;
        }
    }
    r->eflags = s.eflags;
}
GP4_IMPL(0x0053efad, FUN_0053efad, "regs(eax:u32{=0,1,7,0x1f1f,0xffffffff,5,0x12345678}, ebx:u32{=0,1,2,3,5,6,7,0xba6,0xbad,0xbb1,0xbbb}, ecx:u32, edx:u32, ebp:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=pkt_00830010+blocks_0054045b+items_0054d7c0+script_0054d798+slots_00541d5a+kind_00541cdb+slotsel_00540884+host_00b1bb40; gfields={0x0083064c:u32[0..0x3ff], 0x00830654:u32[0..0x3ff], 0x00830658:u32[0..0x3ff], 0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x007ab014:u32, 0x0081e5bc:u32, 0x0083055b:u32{=0,3,0xe,0xf,0x10,0x12345}, 0x008300db*288/4:u32}")
