/* Vol simule : vrai plugin toile_vN.lua + vrai ch_toile.h + physique qui freine comme dans plugins.log du 24/12 (fini le saut : ~30 % de vitesse perdue en 50 ms). */
#include "../lua/krm_lua.c"
#include <math.h>
typedef unsigned char u8; typedef unsigned int u32; typedef unsigned long long u64; typedef struct { float x, y, z; } V3; typedef int H;
static V3 vadd(V3 a, V3 b) { return (V3){ a.x+b.x, a.y+b.y, a.z+b.z }; } static V3 vsub(V3 a, V3 b) { return (V3){ a.x-b.x, a.y-b.y, a.z-b.z }; }
static V3 vmul(V3 a, float s) { return (V3){ a.x*s, a.y*s, a.z*s }; } static float vlen(V3 a) { return sqrtf(a.x*a.x+a.y*a.y+a.z*a.z); } static V3 vnorm(V3 a) { float l = vlen(a); return l > 1e-6f ? vmul(a, 1/l) : (V3){0}; }
static float f_abs(float a) { return fabsf(a); }
static V3 MP = { 0, 0, 1 }, MV; static u64 g_now; static struct { int open; float *tl_rot; } S; static const H ME = 1; static int drv(void) { return 0; }
#define N_ISRAG 1
#define NB(...) 0
#define N_SETPOSN 2
static int nset; static void setpos(V3 p) { MP = p; nset++; }
#define NC(n, h, p, a, b, c, d) setpos(p)
static void vel_set(H h, V3 v) { (void)h; MV = v; }
static float murY = 1e9f, murH = 40;                       /* immeuble : y > murY, haut de murH */
static int rue;                                            /* cas 4 : rue de 24 m, immeubles de 25 a 95 m, ruelles, un pont */
static float toit(V3 p) { if (!rue) return p.y > murY ? murH : 0; float x = fabsf(p.x); if (x < 12 || x > 60) return x > 60 ? 0 : 0; int b = (int)floorf(p.y / 34) + (p.x > 0 ? 40 : 0); float y = p.y - floorf(p.y / 34) * 34; return y < 28 ? 25 + ((b * 7919) % 71 + 71) % 71 : 0; }
static float sol(void) { float t = toit(MP); return MP.z >= t ? t : 0; }
static int solide(V3 p) { return p.z < 0 || p.z < toit(p); }
static V3 los_n; static int los(V3 a, V3 b, int f, H i, V3 *h, H *e) { (void)f; (void)i; (void)e; int n = 40 + (int)(vlen(vsub(b, a)) * 4); for (int k = 0; k <= n; k++) { V3 p = vadd(a, vmul(vsub(b, a), (float)k / n)); if (solide(p)) { if (h) *h = p; V3 o = k ? vadd(a, vmul(vsub(b, a), (k - 1.f) / n)) : a; los_n = (V3){ 0, 0, 1 }; if (solide((V3){ p.x, o.y, o.z })) los_n = (V3){ p.x > 0 ? -1 : 1, 0, 0 }; else if (solide((V3){ o.x, p.y, o.z })) los_n = (V3){ 0, p.y > o.y ? -1 : 1, 0 }; return 1; } } return 0; }
#define NEL(a) (int)(sizeof(a) / sizeof *(a))
static V3 cdir = { 0, 1, 0 }; static V3 cam_dir(void) { return cdir; } static V3 cam_pos(void) { V3 p = vadd(vadd(MP, vmul(cdir, -4)), (V3){ 0, 0, 1 }); return p; }
static int MEe; static V3 efwd(int e) { (void)e; return (V3){ 0, 1, 0 }; } static V3 epos(int e) { (void)e; return MP; } static float head_of(V3 f) { return atan2f(-f.x, f.y) * 57.3f; }
static void pos_set(H h, V3 p, float a) { (void)h; (void)a; MP = p; } static float vdot(V3 a, V3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; } static float f_sqrt(float a) { return sqrtf(a); } static float f_clamp(float a, float l, float h) { return a < l ? l : a > h ? h : a; }
static float f_sin(float x) { return sinf(x); } 
static float rot[24];
static V3 nv_(unsigned long long f, H h, int os, V3 o) { (void)f; (void)h; (void)o; return os == 0x6686685c ? MP : vadd(MP, (V3){ rot[18], rot[19], rot[20] }); }
#define NV(...) nv_(__VA_ARGS__)
/* vrai moteur de pose + vrai dessin de la toile (BASE = dossier teste) */
#define STR2(x) #x
#define STR(x) STR2(x)
#include "../rt/krm_emo_list.h"
#include STR(BASE/krm_toile_seg.h)
#include STR(BASE/pq.inc)
static int ps_gen = 1;
#include STR(BASE/tl_sample.inc)
#include STR(BASE/ch_toile.h)
static float f_cos(float x) { return cosf(x); } static float f_atan2(float y, float x) { return atan2f(y, x); }
typedef struct { V3 r, u, f, p; float sx, sy; } esp_cam; static u8 org_[0x500]; static int dr_ix, dr_org, c_espw; static float dr_ox, dr_oy;
#define DR_ORG(i) ((u64)(uintptr_t)org_)
#define G32(a) (*(u32 *)(uintptr_t)(a))
static float vise_max = 9; static esp_cam CAM; static int esp_view(esp_cam *c) { V3 d = cdir; if (d.z > .32f) d.z = .32f; d = vnorm(d); c->f = vmul(d, -1); c->r = vnorm(tl_x(d, (V3){ 0, 0, 1 })); c->u = tl_x(c->r, d); c->p = vadd(vsub(MP, vmul(d, 6.5f)), (V3){ 0, 0, 1.4f }); if (c->p.z < .6f) c->p.z = .6f; c->sx = 2 * 620.f / 960; c->sy = 2 * 620.f / 540; CAM = *c; return 1; }
static int esp_proj(const esp_cam *c, V3 q, float *x, float *y) { V3 d = vsub(q, c->p); float z = vdot(d, c->f); if (!(z < -.2f)) return 0; *x = .5f - .5f * vdot(d, c->r) * c->sx / z; *y = .5f + .5f * vdot(d, c->u) * c->sy / z; return *x > -3.f && *x < 3.f && *y > -3.f && *y < 3.f; }
static FILE *dl_; static int nl_, nlmax; static void dr_solid(float x, float y, float w, float h, float an, u32 rgb, int a) { nl_++; if (!(x == x && y == y && w == w && h == h) || a < 0 || a > 255) { printf("DESSIN FAUX a %d\n", a); exit(1); } if (dl_) fprintf(dl_, "%f %f %f %f %f %u %d ", x, y, w, h, an, rgb, a); }
static void esp_line(float x0, float y0, float x1, float y1, u32 rgb, int a) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx*dx+dy*dy); if (!(l > .0005f && l < 4)) return; float ux = dx / l, uy = dy / l * .5625f; dr_solid((x0+x1)/2, (y0+y1)/2, l, c_espw / 2160.f * sqrtf(ux*ux+uy*uy), atan2f(-dy, dx), rgb, a); }
#ifndef V8
#include STR(BASE/ch_fil.h)
#else
static void rp_draw(void) {} static void hk_draw(void) {}
#endif
static u8 emo_[12 << 20]; static pclip_t PC; static pq DL[128]; static pv OF;
static void clip_(void) { FILE *h = fopen(STR(BASE) "/emotes_toile.bin", "rb"); if (!h) { puts("pas de clip"); exit(1); } fread(emo_, 1, sizeof emo_, h); fclose(h); u8 *c = emo_ + ((u32 *)emo_)[2 + 118]; PC.fps = *(float *)c; PC.frames = *(uint16_t *)(c + 4); PC.nb = 66; PC.q = (int16_t *)(c + 52 + 28 * 66); PC.off = (float *)(((uintptr_t)(PC.q + PC.frames * 66 * 4) + 3) & ~3ull); }
static int menu_ok, r2, poses_vues; static float hag; static V3 VU; static double T;
static int RET, pvn, bas; static V3 PV; static int l_down(lua_State *L) { lua_pushboolean(L, bas); return 1; }
static int l_vel(lua_State *L) { lua_pushnumber(L, VU.x); lua_pushnumber(L, VU.y); lua_pushnumber(L, VU.z); return 3; }
static int l_pos(lua_State *L) { lua_pushnumber(L, MP.x); lua_pushnumber(L, MP.y); lua_pushnumber(L, MP.z); return 3; }
static int l_set(lua_State *L) { V3 v = { luaL_checknumber(L, 1), luaL_checknumber(L, 2), luaL_checknumber(L, 3) }; if (RET) { PV = v; pvn = RET; return 0; } if (c_toile) tl_hold(v); vel_set(ME, v); return 0; }
static int l_h(lua_State *L) { lua_pushnumber(L, hag); return 1; }
static int l_r2(lua_State *L) { lua_pushnumber(L, r2); return 1; }
static float haut_, pen, pea; static int crochets, bond; static V3 pris; static int ph; static int l_aim(lua_State *L) { static int r0; if (r2 != r0) { r0 = r2; ph = hk_have(); pris = hk_p; crochets += ph; } if (ph) { lua_pushinteger(L, (r2 + 1) / 2); lua_pushnumber(L, pris.x); lua_pushnumber(L, pris.y); lua_pushnumber(L, pris.z); lua_pushboolean(L, 1); lua_pushinteger(L, r2 / 2); return 6; } V3 d = cdir, c = cam_pos(), h = vadd(c, vmul(d, 120)); int k; for (k = 1; k < 1200; k++) if (solide(vadd(c, vmul(d, k * .1f)))) { h = vadd(c, vmul(d, k * .1f)); break; } lua_pushinteger(L, (r2 + 1) / 2); lua_pushnumber(L, h.x); lua_pushnumber(L, h.y); lua_pushnumber(L, h.z); lua_pushboolean(L, k < 1200); lua_pushinteger(L, r2 / 2); return 6; }
static float A0 = 1, AM, AS; static int AN;                /* attirance : distance la plus courte au point colle / distance de depart */
static int l_rope(lua_State *L) { if (lua_isnoneornil(L, 1)) rp_off(); else { rp_set((V3){ lua_tonumber(L, 1), lua_tonumber(L, 2), lua_tonumber(L, 3) }); if (AN) { AS += AM / A0; } A0 = AM = vlen(vsub(rp_p, MP)); AN++; } return 0; }
static int l_hooks(lua_State *L) { hk_on = g_now; return 0; }
static int l_cam(lua_State *L) { V3 c = cam_pos(); lua_pushnumber(L, c.x); lua_pushnumber(L, c.y); lua_pushnumber(L, c.z); return 3; }
static float STX, STY; static int l_stick(lua_State *L) { lua_pushnumber(L, STX); lua_pushnumber(L, bond ? 1 : STY); return 2; }
static int l_time(lua_State *L) { lua_pushnumber(L, T); return 1; }
static int l_mset(lua_State *L) { const char *n = luaL_checkstring(L, 1); if (!strcmp(n, "Pose toile")) { c_toile = luaL_checkinteger(L, 2); poses_vues |= 1 << c_toile; } return 0; }
static int l_mget(lua_State *L) { if (!strcmp(luaL_checkstring(L, 1), "Pose toile") && !menu_ok) lua_pushnil(L); else lua_pushinteger(L, 1); return 1; }
static const char *STUB = "player_aim=c_aim local non=function() return false end\nplayer={aim=c_aim,velocity=c_vel,pos=c_pos,set_velocity=c_set,height=c_h,heading=function() return 0 end,dead=non,in_vehicle=non,swimming=non,noclip=non,weapon=function() return 0xa2719263 end}\n"
 "pad={trigger=function() return c_r2() end,down=c_down,stick=c_stick}\nmenu={get=c_mget,set=c_mset,on=function() end,off=function() end,is_open=non}\ntime=c_time world={sound=function() end,rope=c_rope,hooks=c_hooks} notify=function() end\n"
 "hud={rect=function() end,remove=function() end,clear=function() end} native={ME=1,call=function(n) if n=='GET_FINAL_RENDERED_CAM_COORD' then return c_cam() end return false end}\n"
 "every=function(s,f) TM=TM or {} TM[#TM+1]={s=s,f=f,at=0} end\non=function(e,f) if e=='tick' then TICK=f elseif e=='press' then PRESS=f end end\nif not VERB then print=function() end end\n"
 "function PAS(dt) for _,t in ipairs(TM) do if time()>=t.at then t.at=time()+t.s t.f() end end TICK(dt) end\n";
static float JK[4000]; static int NJ, saltos, courses; static int cmpf(const void *a, const void *b) { float x = *(float *)a, y = *(float *)b; return x < y ? -1 : x > y; }
int main(int ac, char **av)
{
    clip_();
    menu_ok = atoi(av[2]); int cas = atoi(av[3]); float fps = ac > 4 ? atof(av[4]) : 60; haut_ = getenv("VISE") ? atof(getenv("VISE")) : -.1f; int dur = getenv("DUR") != 0; if (cas >= 2) murY = 60; if (cas == 3) murH = 15; if (cas >= 4 && cas != 8) { rue = 1; murY = 1e9f; } if (cas == 8) { murH = 200; murY = 24; } int dernier = 0;
    lua_State *L = luaL_newstate(); luaL_requiref(L, "_G", luaopen_base, 1); luaL_requiref(L, "math", luaopen_math, 1); luaL_requiref(L, "string", luaopen_string, 1); lua_settop(L, 0);
    RET = getenv("RET") ? atoi(getenv("RET")) : 0; lua_register(L, "c_down", l_down); lua_register(L, "c_vel", l_vel); lua_register(L, "c_pos", l_pos); lua_register(L, "c_aim", l_aim); lua_register(L, "c_rope", l_rope); lua_register(L, "c_hooks", l_hooks); lua_register(L, "c_cam", l_cam); lua_register(L, "c_stick", l_stick); S.tl_rot = rot; lua_register(L, "c_set", l_set); lua_register(L, "c_h", l_h); lua_register(L, "c_r2", l_r2); lua_register(L, "c_time", l_time); lua_register(L, "c_mset", l_mset); lua_register(L, "c_mget", l_mget);
    static char src[65536]; FILE *f = fopen(av[1], "rb"); size_t n = fread(src, 1, sizeof src, f); fclose(f);
    if (getenv("VERB")) { lua_pushboolean(L, 1); lua_setglobal(L, "VERB"); }
    if (luaL_dostring(L, STUB) || luaL_loadbuffer(L, src, n, "toile") || lua_pcall(L, 0, 0, 0)) { printf("LUA %s\n", lua_tostring(L, -1)); return 1; }
    float dt = 1 / fps, vmax = 0, hmax = 0, dmin = 9, dmoy = 0, sautmax = 0; int fr = 0, air = 0; MV = (V3){ 0, 0, 0 }; double saut = 0; V3 av0 = MP;
    for (; T < 20; fr++) {
        if (cas == 7) STY = -1; if (cas == 8) { STY = sinf(T * .9f); STX = cosf(T * .6f); }
        T += dt; g_now = (u64)(T * 1e6); r2 = T < 1 ? 0 : 1 + (int)((T - 1) / (cas == 8 ? 30. : cas == 7 ? 3.4 : cas == 6 ? 4.6 : getenv("CAD") ? atof(getenv("CAD")) : 1.7)); { float a = cas == 7 ? (T < 9 ? .5f : -.5f) : cas >= 4 && cas != 8 ? .45f * sinf(T * .7f) : 0, h = cas == 5 || cas == 6 ? .25f + .95f * sinf(T * .55f) : cas == 7 ? .5f : haut_; cdir = vnorm((V3){ sinf(a), cosf(a), h }); }   /* un appui bref toutes les 1,7 s, depart arrete au sol */
        { static int a; static double ta; if (getenv("TENU") && T >= 1) { r2 = 1 + (int)((T - 1) / .21); bas = 1; } else { if (r2 != a) ta = T; bas = r2 && T - ta < .1; } a = r2; }   /* TENU : gachette tenue qui tremble, comme dans le journal du 24/12 */
        /* physique du jeu : le script a pose MV ; deplacement, puis chute qui freine */
        if (dur && T > saut) { MV.x *= .35f; MV.y *= .35f; MV.z = MV.z * .35f - 3; }   /* pire cas : le jeu ecrase la vitesse avant de bouger le perso */
        V3 p = vadd(MP, vmul(MV, dt)); if (solide((V3){ MP.x, p.y, MP.z })) { p.y = MP.y; MV.y = 0; } if (solide((V3){ p.x, p.y, MP.z })) { p.x = MP.x; MV.x = 0; }
        if (p.z < sol() + 1) { p.z = sol() + 1; if (MV.z < 0) MV.z = 0; MV.x *= .8f; MV.y *= .8f; }
        MP = p; MV.z -= 9.8f * dt; if (T > saut) { float k = powf(.7f, dt / .05f); MV.x *= k; MV.y *= k; if (MV.z > -14) MV.z -= 60 * dt; }
        float hh = MP.z - 1 - sol(); if (fr % 6 == 0) hag = hh;
        tl_move(); tl_body(); hk_find(); if ((cas == 5 || cas == 6) && (int)(T / 1.13) != dernier) { dernier = (int)(T / 1.13); bond = dernier % 4 == 3; lua_getglobal(L, "PRESS"); lua_pushstring(L, "CROSS"); if (lua_pcall(L, 1, 0, 0)) { printf("LUA %s\n", lua_tostring(L, -1)); return 1; } } { float n = rot[0]*rot[0]+rot[1]*rot[1]+rot[2]*rot[2]+rot[3]*rot[3]; if (c_toile && !(n > .98f && n < 1.02f)) { printf("ROTATION FAUSSE %f\n", n); return 1; } if (rot[0] * 2 * rot[3] > pen) pen = rot[0] * 2 * rot[3]; if (rot[0] * 2 * rot[3] < pea) pea = rot[0] * 2 * rot[3]; } if (RET && pvn && !--pvn) { if (c_toile) tl_hold(PV); vel_set(ME, PV); } if (fr % 2 == 0) VU = tl_left ? tl_r : MV;
        { if (rp_st == 1) { float d = vlen(vsub(rp_p, MP)); if (d < AM) AM = d; } static V3 v0, a0; static int k, po; V3 a = vmul(vsub(tl_v, v0), fps); v0 = tl_v; if (hh > 2 && c_toile && k < 4000) JK[k++] = vlen(vsub(a, a0)); a0 = a; NJ = k; if (c_toile != po && (c_toile == 4 || c_toile == 11 || c_toile == 12)) saltos++; if (c_toile == 3 && po != 3) courses++; po = c_toile; }
        if (RET) { static double n, d; if (T >= n) { lua_getglobal(L, "PAS"); lua_pushnumber(L, T - d); d = T; n = T + .05; if (lua_pcall(L, 1, 0, 0)) { printf("LUA %s\n", lua_tostring(L, -1)); return 1; } } }
        else if (fr % (fps > 40 ? 3 : 2) == 0) { lua_getglobal(L, "PAS"); lua_pushnumber(L, dt * (fps > 40 ? 3 : 2)); if (lua_pcall(L, 1, 0, 0)) { printf("LUA %s\n", lua_tostring(L, -1)); return 1; } }
        {   static int vu, von; if (c_toile) { if (!von) ps_gen++; von = 1; g_tl_n = c_toile; memcpy(g_tl_rot, rot, sizeof g_tl_rot); tl_sample(&PC, (float)T, DL, &OF); if (sizeof g_tl_rot > 16) memcpy(rot + 18, g_tl_rot + 18, 12);
                for (int e = 0; e < 66; e++) if (!(fabsf(DL[e].x*DL[e].x+DL[e].y*DL[e].y+DL[e].z*DL[e].z+DL[e].w*DL[e].w - 1) < 1e-3f)) { printf("OS FAUX %d\n", e); return 1; }
                if (getenv("POSE")) { static FILE *q; if (!q) q = fopen(getenv("POSE"), "wb"); float h[5] = { T, c_toile, tl_v.x, tl_v.y, tl_v.z }; fwrite(h, 4, 5, q); fwrite(DL, 16, 66, q); fflush(q); } } else von = 0;
            nl_ = 0; int fi = getenv("FILM") && fr % 3 == 0; if (fi) { esp_cam k; esp_view(&k); fprintf(stderr, "%f %f %f %f %d %f %f %f ", T, MP.x, MP.y, MP.z, c_toile, CAM.p.x, CAM.p.y, CAM.p.z); for (int e = 0; e < 66; e++) fprintf(stderr, "%.4f %.4f %.4f %.4f ", DL[e].x, DL[e].y, DL[e].z, DL[e].w); fprintf(stderr, "%f %f %f ", OF.x, OF.y, OF.z); dl_ = stderr; }
            hk_draw(); rp_draw(); if (fi) fprintf(stderr, "\n"); dl_ = 0; if (nl_ > nlmax) nlmax = nl_; }
        if (MP.z < .5f || solide(MP)) { printf("DANS LE MUR %.1f %.1f %.1f\n", MP.x, MP.y, MP.z); return 1; }
        V3 d = vsub(MP, av0); float v = vlen(d) / dt; if (v > sautmax) sautmax = v; av0 = MP; if (hh > 1.4f) air++; if (hh > hmax) hmax = hh; if (v > vmax) vmax = v;
        if (ac > 5 && fr % (int)(fps / 2) == 0) printf("  t=%.1f y=%.0f h=%.1f v=%.0f pose %d\n", T, MP.y, hh, v, c_toile);
    }
    printf("cas %d menu %d %2.0f i/s : distance %4.0f m, vitesse moyenne %4.1f, max %4.1f m/s, hauteur max %5.1f, en l'air %3d %%, reculs position %d, poses vues %#x, penche %.0f a %.0f deg, crochets pris %d/%d, aretes %d\n", cas, menu_ok, fps, MP.y, MP.y / T, vmax, hmax, 100 * air / fr, nset, poses_vues, asinf(pea < -1 ? -1 : pea) * 57.3f, asinf(pen > 1 ? 1 : pen) * 57.3f, crochets, r2, hk_ne);
    printf("   attirance %.2f sur %d toiles\n", AN > 1 ? AS / (AN - 1) : 1, AN);
    qsort(JK, NJ, 4, cmpf); printf("   saltos %d, courses mur %d, a-coups (saut acceleration) med %.0f p95 %.0f p99 %.0f\n", saltos, courses, JK[NJ / 2], JK[NJ * 95 / 100], JK[NJ * 99 / 100]);
    printf("   traits dessines par image : %d au plus\n", nlmax); return 0;
}
