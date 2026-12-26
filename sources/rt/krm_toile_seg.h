/* genere par tools/toile_poses.py - ne pas editer */
#define TL_CLIP 118   /* clip 119 de emotes.bin : nos poses de balancement */
#define TL_N 19
#define TL_FRAMES 367
static const struct { uint16_t start; uint8_t n, loop; } TL_SEG[TL_N] = {
    { 0, 7, 0 },   /* 1 TIR */
    { 7, 25, 2 },   /* 2 BALANCE */
    { 32, 15, 3 },   /* 3 COURSE */
    { 47, 14, 0 },   /* 4 SALTO */
    { 61, 72, 1 },   /* 5 CHUTE */
    { 133, 12, 1 },   /* 6 PIQUE */
    { 145, 14, 0 },   /* 7 RECEPTION */
    { 159, 15, 3 },   /* 8 MUR */
    { 174, 7, 0 },   /* 9 TIR_G */
    { 181, 25, 2 },   /* 10 BALANCE_G */
    { 206, 25, 0 },   /* 11 VRILLE */
    { 231, 18, 0 },   /* 12 SALTO_ARR */
    { 249, 15, 1 },   /* 13 ZIP */
    { 264, 24, 1 },   /* 14 ETOILE */
    { 288, 15, 1 },   /* 15 ZIP_G */
    { 303, 25, 2 },   /* 16 BALANCE_2 */
    { 328, 25, 2 },   /* 17 BALANCE_2G */
    { 353, 7, 0 },   /* 18 TIR_2 */
    { 360, 7, 0 },   /* 19 TIR_2G */
};
