/* Banc des poses Toile : vrai code tl_sample (extrait de krm_pose.h), vrai clip 119 de emotes_toile.bin. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "../rt/krm_emo_list.h"
#include "../rt/krm_toile_seg.h"
typedef struct { float x, y, z, w; } pq; typedef struct { float x, y, z; } pv;
static pv v_add(pv a, pv b) { return (pv){ a.x + b.x, a.y + b.y, a.z + b.z }; }
static pv v_sub(pv a, pv b) { return (pv){ a.x - b.x, a.y - b.y, a.z - b.z }; }
static pv v_mul(pv a, float s) { return (pv){ a.x * s, a.y * s, a.z * s }; }
static pq q_nlerp(pq a, pq b, float t)
{ if (a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w < 0) b = (pq){ -b.x,-b.y,-b.z,-b.w }; pq r = { a.x+(b.x-a.x)*t, a.y+(b.y-a.y)*t, a.z+(b.z-a.z)*t, a.w+(b.w-a.w)*t }; float l = sqrtf(r.x*r.x+r.y*r.y+r.z*r.z+r.w*r.w); if (!(l > 1e-8f)) return (pq){0,0,0,1}; return (pq){ r.x/l, r.y/l, r.z/l, r.w/l }; }
static pq q_norm(pq a) { return q_nlerp(a, a, 0); }
static pq q_mul(pq a, pq b) { return (pq){ a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y, a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x, a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w, a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z }; } static pv q_rot(pq q, pv v) { (void)q; return v; }
static int ps_gen = 1;
#include "/tmp/tl_sample.inc"
static uint8_t f[32 << 20];
#define CHECK(x) do { if (!(x)) { printf("ECHEC ligne %d : %s\n", __LINE__, #x); return 1; } } while (0)
static float ang(pq a, pq b) { float d = fabsf(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w); return 2 * acosf(d > 1 ? 1 : d) * 57.2958f; }
int main(int ac, char **av)
{
    FILE *h = fopen(av[1], "rb"), *g = fopen(av[2], "rb"); static uint8_t o[32 << 20];
    size_t n = fread(f, 1, sizeof f, h), m = fread(o, 1, sizeof o, g); uint32_t *t = (uint32_t *)f, *u = (uint32_t *)o;
    CHECK(!memcmp(f, "KEMO", 4) && t[1] == 119 && u[1] == 118);
    for (int i = 0; i < 118; i++) { uint32_t e = i < 117 ? u[3 + i] : (uint32_t)m, l = e - u[2 + i]; CHECK(!memcmp(f + t[2 + i], o + u[2 + i], l)); CHECK(t[3 + i] - t[2 + i] == l || t[3 + i] - t[2 + i] == ((l + 15) & ~15u)); }
    uint8_t *c = f + t[2 + 118]; size_t sz = n - t[2 + 118]; CHECK(sz <= 0x31200); pclip_t p;
    p.fps = *(float *)c; p.frames = *(uint16_t *)(c + 4); p.nb = *(uint16_t *)(c + 8); CHECK(p.nb == 66 && p.frames == TL_FRAMES);
    p.q = (int16_t *)(c + 52 + 28 * 66); p.off = (float *)(((uintptr_t)(p.q + p.frames * 66 * 4) + 3) & ~3ull); CHECK((uint8_t *)(p.off + 3 * p.frames) <= f + n);
    pq d[128], v[128]; pv of; int have = 0; float T = 0, pire = 0, pirep = 0; int pn = 0; srand(1);
    /* chaque pose seule : bornes, continuite, boucle fermee */
    for (int k = 1; k <= TL_N; k++) { g_tl_n = k; ps_gen++; have = 0; float mx = 0; for (T = 0; T < 5; T += 1 / 120.f) { tl_sample(&p, T, d, &of); CHECK(of.z <= .55f && of.z >= -.9f);
            for (int e = 0; e < 66; e++) { CHECK(fabsf(d[e].x*d[e].x+d[e].y*d[e].y+d[e].z*d[e].z+d[e].w*d[e].w - 1) < 1e-3f); if (have) { float a = ang(d[e], v[e]); if (a > mx) mx = a; } } memcpy(v, d, sizeof v); have = 1; }
        printf("pose %2d : saut max %.2f deg par image (120 i/s)\n", k, mx); CHECK(mx < 14); }
    /* changements au hasard, y compris pendant un fondu, a 30/60/120 i/s, 2 appels par image */
    ps_gen++; have = 0; T = 0; for (int i = 0; i < 200000; i++) { float dt = 1.f / (float[]){ 30, 60, 120 }[i / 5000 % 3]; int neuf = 0; if (rand() % 20 == 0) { int k = 1 + rand() % TL_N; neuf = k != g_tl_n; g_tl_n = k; }
        T += dt; tl_sample(&p, T, d, &of); pv o2; pq d2[128]; tl_sample(&p, T, d2, &o2); for (int e = 0; e < 66; e++) { CHECK(ang(d[e], d2[e]) < .2f); if (have) { float a = ang(d[e], v[e]) / dt; if (neuf && ang(d[e], v[e]) > pirep) pirep = ang(d[e], v[e]); if (a > pire) { pire = a; pn = g_tl_n; } } } memcpy(v, d, sizeof v); have = 1; if (T > 200) { T = 0; ps_gen++; have = 0; } }
    printf("changements : pire vitesse %.0f deg/s (vers pose %d), a l'image du changement %.3f deg\n", pire, pn, pirep); CHECK(pirep < 1); CHECK(pire < 6000);
    g_tl_n = 99; tl_sample(&p, 1, d, &of); g_tl_n = 0; tl_sample(&p, -1, d, &of); puts("OK"); return 0;
}
