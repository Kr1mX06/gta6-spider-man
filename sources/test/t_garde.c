#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>
static FILE *L; static uint8_t M[0x800000]; static char J[65536];
static void out(const char *f, ...) { va_list a; va_start(a, f); vsnprintf(J + strlen(J), 4000, f, a); va_end(a); }
static int casse; 
static int rd(uint64_t a, void *d, uint32_t n) { if (casse) return 1; memcpy(d, M + (a - 0x1000000), n); return 0; }
static int wr(uint64_t a, const void *s, uint32_t n) { memcpy(M + (a - 0x1000000), s, n); return 0; }
#define KRM_RT2_FGM 0x1000u
#include "../krm_garde.h"
#define OK(x) do { if (!(x)) { printf("FAUX ligne %d : %s\n%s", __LINE__, #x, J); return 1; } } while (0)
int main(void)
{
    uint64_t st = 0x1000000 + GD_ST; uint32_t *c = (uint32_t *)(M + GD_CODE), *f = (uint32_t *)(M + GD_FENCE); int t = 1; uint32_t k = 1;
    garde(0x1000000, st, 0, 0, 0, t++); garde(0x1000000, 0, 1, 0, 0, t++); OK(!J[0]);
    uint64_t *g = (uint64_t *)(M + 0x1000); *g = 0x1000000; memcpy(c, KRM_OVL, 212); garde(0x1000000, st, 1, 0, 0, t++); OK(strstr(J, "memoire du menu 0x1000000")); J[0] = 0;
    *g = 0x800000000ull; garde(0x1000000, st, 1, 0, 0, t++); OK(strstr(J, "TEMOIN ECRASE 0x800000000 au lieu de 0x1000000")); OK(*g == 0x1000000); puts(J); J[0] = 0;                    /* pas pret : rien */
    memcpy(c, KRM_OVL, 212); f[0] = f[16] = 7;
    for (int i = 0; i < 50; i++) garde(0x1000000, st, 1, 10, k++, t++); OK(!J[0]);             /* jeu normal : rien */
    c[4] ^= 1; c[9] = 0; garde(0x1000000, st, 1, 10, k++, t++); OK(strstr(J, "2 mots sur 53, 1er 4")); OK(!memcmp(c, KRM_OVL, 212)); J[0] = 0;
    garde(0x1000000, st, 1, 10, k++, t++); OK(!J[0]);
    f[0] = 9; f[16] = 7; for (int i = 0; i < 30; i++) garde(0x1000000, st, 1, 12, k, t++); OK(strstr(J, "DANS le dessin")); OK(strstr(J, "images menu 12 (avant 12)") || strstr(J, "(avant 10)")); OK(!strstr(strstr(J, "garde") + 5, "garde")); puts(J); J[0] = 0;
    k++; f[16] = 9; garde(0x1000000, st, 1, 12, k, t++); for (int i = 0; i < 9; i++) garde(0x1000000, st, 1, 12, k, t++); OK(strstr(J, "pas en cause")); J[0] = 0;
    casse = 1; garde(0x1000000, st, 1, 0, k, t++); garde(0x1000000, st, 1, 0, k, t++); OK(strstr(J, "illisible")); puts("garde OK"); return 0;
}
