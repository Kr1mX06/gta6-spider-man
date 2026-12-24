/* genere par tools/toile_poses.py - ne pas editer */
#define TL_CLIP 118   /* clip 119 de emotes.bin : nos poses de balancement */
#define TL_N 14
#define TL_FRAMES 229
static const struct { uint8_t start, n, loop; } TL_SEG[TL_N] = {
    { 0, 7, 0 },   /* 1 TIR */
    { 7, 21, 1 },   /* 2 BALANCE */
    { 28, 18, 1 },   /* 3 JAMBES */
    { 46, 14, 0 },   /* 4 SALTO */
    { 60, 33, 1 },   /* 5 CHUTE */
    { 93, 12, 1 },   /* 6 PIQUE */
    { 105, 14, 0 },   /* 7 RECEPTION */
    { 119, 12, 1 },   /* 8 MUR */
    { 131, 7, 0 },   /* 9 TIR_G */
    { 138, 21, 1 },   /* 10 BALANCE_G */
    { 159, 25, 0 },   /* 11 VRILLE */
    { 184, 18, 0 },   /* 12 SALTO_ARR */
    { 202, 9, 1 },   /* 13 ZIP */
    { 211, 18, 1 },   /* 14 ETOILE */
};
