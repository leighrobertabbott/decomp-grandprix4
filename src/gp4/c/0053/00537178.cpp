#include <gp4/gp4.h>

// Looks for the CD-ROM track file (0x005370bd) and stores its result (1 when found) at 0x00a69878; stores the
// first character of the track path "X:\sound\pc\tk3.st1" (the drive letter, 'X' until 0x005370bd patches it)
// at 0x00a6987c and returns it zero-extended in eax.
// FUNCTION: GP4 0x00537178
uint32_t __cdecl FUN_00537178() {
    GP4_GLOBAL(uint32_t, 0x00a69878) = gp4::cdecl_<0x005370bd, uint32_t>();
    const uint32_t letter = GP4_GLOBAL(uint8_t, 0x0082972a);
    GP4_GLOBAL(uint32_t, 0x00a6987c) = letter;
    return letter;
}
GP4_IMPL(0x00537178, FUN_00537178, "cdecl() -> u32; globals=fuzz:i32")
