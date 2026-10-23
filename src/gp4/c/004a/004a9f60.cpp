#include <gp4/gp4.h>

// Points the two 26-entry pointer tables at 0x00a647a0 and 0x00a60720 at fixed blocks of game data
// (entries 0 and 1 share one block; the even entries 2..24 and the odd entries 3..25 walk two
// separate block series). Always returns 0.
// FUNCTION: GP4 0x004a9f60
int __cdecl FUN_004a9f60() {
    uint8_t** a = GP4_ARRAY(uint8_t*, 0x00a647a0);
    uint8_t** b = GP4_ARRAY(uint8_t*, 0x00a60720);

    a[2] = GP4_ARRAY(uint8_t, 0x007674dc);
    a[0] = GP4_ARRAY(uint8_t, 0x007572dc);
    a[1] = GP4_ARRAY(uint8_t, 0x007572dc);
    a[4] = GP4_ARRAY(uint8_t, 0x0076755c);
    b[0] = GP4_ARRAY(uint8_t, 0x007738dc);
    b[1] = GP4_ARRAY(uint8_t, 0x007738dc);
    a[6] = GP4_ARRAY(uint8_t, 0x007694dc);
    a[8] = GP4_ARRAY(uint8_t, 0x0076955c);
    a[10] = GP4_ARRAY(uint8_t, 0x0076b6dc);
    a[12] = GP4_ARRAY(uint8_t, 0x0076b71c);
    a[14] = GP4_ARRAY(uint8_t, 0x0076b75c);
    a[16] = GP4_ARRAY(uint8_t, 0x0076b79c);
    a[18] = GP4_ARRAY(uint8_t, 0x0076f6dc);
    a[20] = GP4_ARRAY(uint8_t, 0x0076f71c);
    a[22] = GP4_ARRAY(uint8_t, 0x0076f75c);
    a[24] = GP4_ARRAY(uint8_t, 0x0076f79c);
    a[3] = GP4_ARRAY(uint8_t, 0x007900dc);
    a[5] = GP4_ARRAY(uint8_t, 0x0079015c);
    a[7] = GP4_ARRAY(uint8_t, 0x007920dc);
    a[9] = GP4_ARRAY(uint8_t, 0x0079215c);
    a[11] = GP4_ARRAY(uint8_t, 0x007942dc);
    a[13] = GP4_ARRAY(uint8_t, 0x0079431c);
    a[15] = GP4_ARRAY(uint8_t, 0x0079435c);
    a[17] = GP4_ARRAY(uint8_t, 0x0079439c);
    a[19] = GP4_ARRAY(uint8_t, 0x007982dc);
    a[21] = GP4_ARRAY(uint8_t, 0x0079831c);
    a[23] = GP4_ARRAY(uint8_t, 0x0079835c);
    a[25] = GP4_ARRAY(uint8_t, 0x0079839c);
    b[2] = GP4_ARRAY(uint8_t, 0x00783adc);
    b[4] = GP4_ARRAY(uint8_t, 0x00783b5c);
    b[6] = GP4_ARRAY(uint8_t, 0x00785adc);
    b[8] = GP4_ARRAY(uint8_t, 0x00785b5c);
    b[10] = GP4_ARRAY(uint8_t, 0x00787cdc);
    b[12] = GP4_ARRAY(uint8_t, 0x00787d1c);
    b[14] = GP4_ARRAY(uint8_t, 0x00787d5c);
    b[16] = GP4_ARRAY(uint8_t, 0x00787d9c);
    b[18] = GP4_ARRAY(uint8_t, 0x0078bcdc);
    b[20] = GP4_ARRAY(uint8_t, 0x0078bd1c);
    b[22] = GP4_ARRAY(uint8_t, 0x0078bd5c);
    b[24] = GP4_ARRAY(uint8_t, 0x0078bd9c);
    b[3] = GP4_ARRAY(uint8_t, 0x0079c4dc);
    b[5] = GP4_ARRAY(uint8_t, 0x0079c55c);
    b[7] = GP4_ARRAY(uint8_t, 0x0079e4dc);
    b[9] = GP4_ARRAY(uint8_t, 0x0079e55c);
    b[11] = GP4_ARRAY(uint8_t, 0x007a06dc);
    b[13] = GP4_ARRAY(uint8_t, 0x007a071c);
    b[15] = GP4_ARRAY(uint8_t, 0x007a075c);
    b[17] = GP4_ARRAY(uint8_t, 0x007a079c);
    b[19] = GP4_ARRAY(uint8_t, 0x007a46dc);
    b[21] = GP4_ARRAY(uint8_t, 0x007a471c);
    b[23] = GP4_ARRAY(uint8_t, 0x007a475c);
    b[25] = GP4_ARRAY(uint8_t, 0x007a479c);
    return 0;
}
GP4_IMPL(0x004a9f60, FUN_004a9f60, "cdecl() -> i32")
