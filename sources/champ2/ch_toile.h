/* ch_toile.h - plugin Toile, cote jeu. Des que le saut est fini, le jeu ecrase la vitesse posee par un script (essai du 24/12 : 28 m/s demandes, 19 puis 10 reels).
 * Tant que le plugin donne une vitesse et une pose, on la tient a chaque image et on rattrape l'ecart par la position (comme le super sprint), rayon devant : un mur arrete. */
static u32 w_cur(void); static int w_unarmed(u32 h);
static int c_toile;            /* ligne "Pose toile" : 0 = aucune */
static int tl_left;            /* images restantes : 0,2 s sans ordre du plugin = le jeu reprend la main */
static V3 tl_v, tl_r;          /* vitesse voulue, vitesse vraiment obtenue (rendue au plugin) */
static V3 tl_c, tl_a; static u64 tl_ct;    /* dernier ordre, et la pente depuis le precedent : entre deux ordres (20 par seconde) la vitesse continue de changer a chaque image */
static V3 tl_wn; static u64 tl_wt;         /* mur le long duquel il glisse */
static void tl_hold(V3 v)
{
    float d = (float)(g_now - tl_ct) * 1e-6f; V3 e = vsub(v, tl_c);
    if (tl_left && d < .15f && vlen(e) < 9.f) tl_a = vmul(vadd(tl_a, vmul(e, 1.f / (d < .045f ? .045f : d))), .5f); else tl_a = (V3){ 0, 0, 0 }; if (!tl_left) tl_r = v;   /* pente adoucie : les ordres arrivent a intervalles irreguliers */
    tl_c = v; tl_ct = g_now; if (!tl_left) tl_v = v; tl_left = 12;
}
static int tl_libre(V3 st)     /* rien sur ce pas ? marge .6 m devant, pieds compris en descente */
{
    V3 a = vadd(MP, ((V3){ 0, 0, .3f })), q = vadd(a, vadd(st, vmul(vnorm(st), .6f))); if (st.z < 0.f) q.z -= .8f;
    if (los(a, q, 0x13, ME, 0, 0)) return 0;
    if (st.x * st.x + st.y * st.y < 1e-6f) return 1;
    a.z -= 1.f; q = vadd(a, vadd(st, vmul(vnorm(st), .6f))); return !los(a, q, 0x13, ME, 0, 0);   /* les pieds : rebord de toit */
}
static void tl_move(void)
{
    static V3 ref; static u64 t0; static int on;
    if (!tl_left) { on = 0; return; }
    if (!c_toile || drv() || S.open || NB(N_ISRAG, ME)) { tl_left = on = 0; return; }
    tl_left--; float dt = on ? (float)(g_now - t0) * 1e-6f : 0.f; t0 = g_now; if (dt > .05f) dt = .05f;
    if (!on) { on = 1; ref = MP; }
    { float q = (float)(g_now - tl_ct) * 1e-6f; V3 w = vadd(tl_c, vmul(tl_a, q > .07f ? .07f : q)); tl_v = vadd(tl_v, vmul(vsub(w, tl_v), f_clamp(dt * 20.f, 0.f, 1.f))); }   /* jamais de marche dans la vitesse */
    V3 st = vsub(vadd(ref, vmul(tl_v, dt)), MP); float l = vlen(st), m = vlen(tl_v) * dt + .05f;      /* ce qui manque depuis l'image d'avant */
    if (l > 3.f) { ref = MP; vel_set(ME, tl_v); return; }                                                  /* teleporte ailleurs : on repart de la */
    if (l > m) st = vmul(st, m / l);
    V3 ob = tl_v, np = MP; int gl = 0;
    if (l > .02f) {
        int ok = tl_libre(st);
        if (!ok) {                                       /* mur de biais : on glisse le long au lieu de s'arreter net */
            V3 n = los_n; n.z = 0.f; float q = vlen(n), h = f_sqrt(st.x * st.x + st.y * st.y);
            if (q > .3f && h > .02f) { n = vmul(n, 1.f / q); float c = vdot(st, n); if (c < 0.f && -c < .82f * h) { V3 s2 = vsub(st, vmul(n, c * 1.02f)); if (tl_libre(s2)) { ok = gl = 1; tl_wn = n; tl_wt = g_now; st = s2; float w = vdot(ob, n); if (w < 0.f) ob = vsub(ob, vmul(n, w)); } } }
        }
        if (!ok) { gl = 1; st.x = st.y = 0.f; ob.x = ob.y = 0.f; if (f_abs(st.z) < .005f || !tl_libre(st)) { st.z = 0.f; ob.z = 0.f; } }
        if (st.x != 0.f || st.y != 0.f || st.z != 0.f) { np = vadd(MP, st); NC(N_SETPOSN, ME, np, 1, 1, 1, 0.f); }
    }
    ref = np; tl_r = gl ? ob : tl_c; vel_set(ME, ob);
}
/* ---- la toile et le corps ---- */
static int rp_st;              /* 0 rien, 1 accrochee, 2 lachee : elle reste collee au mur et retombe */
static V3 rp_p, rp_h, rp_v, rp_n, hk_n, hk_p; static u64 rp_t; static float rp_l;
static V3 tb_up = { 0, 0, 1 }, tb_uv, tb_f = { 0, 1, 0 }, tb_h = { 0, 1, 0 }, tb_a, tb_pv;      /* corps dans le monde, vitesse de bascule, acceleration ressentie */
static V3 tl_x(V3 a, V3 b) { return (V3){ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
#define N_BONE 0x703d7c0ull     /* GET_PED_BONE_COORDS : perso, os (hachage du nom), decalage */
static V3 hd_r; static int hd_ok;      /* vraie main du squelette, mesuree depuis sa racine : les deux ont le meme age, la vitesse ne compte pas */
static void hd_lit(int g)
{
    V3 o = { .07f, 0, 0 }, z = { 0, 0, 0 }, a = NV(N_BONE, ME, (int)(g ? 0xa49bbd43u : 0xb35aba83u), o), b = NV(N_BONE, ME, (int)0x6686685cu, z);
    hd_r = vsub(a, b); float l = vlen(hd_r); hd_ok = vlen(b) > 1.f && l > .15f && l < 1.4f;
}
static V3 rp_hand(void)        /* la main qui tient ; a defaut, calculee par le moteur de pose */
{
    if (hd_ok) return vadd(epos(MEe), hd_r);
    V3 f = efwd(MEe), r; const float *q = S.tl_rot; f.z = 0; f = vnorm(f); r = (V3){ f.y, -f.x, 0 };
    if (!q || !(f_abs(q[18]) + f_abs(q[19]) + f_abs(q[20]) > .1f)) return vadd(epos(MEe), vmul(tb_up, .95f));
    return vadd(epos(MEe), vadd(vadd(vmul(r, q[18]), vmul(f, q[19])), ((V3){ 0, 0, q[20] - .05f })));
}
static void rp_set(V3 p) { rp_p = p; rp_t = g_now; rp_st = 1; V3 e = vsub(p, hk_p); rp_n = vdot(e, e) < 4.f ? hk_n : (V3){ 0, 0, 1 }; }
static void rp_off(void) { if (rp_st == 1) { rp_h = rp_hand(); rp_v = vmul(tl_left ? tl_v : MV, .5f); rp_l = vlen(vsub(rp_h, rp_p)); rp_t = g_now; rp_st = 2; } }
static void rp_tick(float dt)  /* bout lache : tombe, freine par l'air, retenu par la longueur du fil */
{
    if (rp_st != 2) return; if (g_now - rp_t > 1300000) { rp_st = 0; return; }
    rp_v = vmul(rp_v, 1.f - f_clamp(dt * 1.4f, 0.f, .5f)); rp_v.z -= 13.f * dt; rp_h = vadd(rp_h, vmul(rp_v, dt));
    V3 w = vsub(rp_h, rp_p); float l = vlen(w); if (l > rp_l && l > .1f) { w = vmul(w, 1.f / l); rp_h = vadd(rp_p, vmul(w, rp_l)); float c = vdot(rp_v, w); if (c > 0.f) rp_v = vsub(rp_v, vmul(w, c)); }
}
static int tl_g(void) { return c_toile == 9 || c_toile == 10 || c_toile == 15 || c_toile == 17 || c_toile == 19; }      /* poses de la main gauche */
static int tl_bal(void) { return c_toile == 2 || c_toile == 10 || c_toile == 16 || c_toile == 17; }                       /* balancement, a une ou deux mains */
static void tl_body(void)
{
    static u64 t0; static int on, pose, li; static float ph, hw, wl[4]; float dt = (float)(g_now - t0) * 1e-6f; t0 = g_now; if (dt > .05f) dt = .05f; rp_tick(dt); if (!S.tl_rot) return;
    if (!c_toile || drv()) { if (on) { on = 0; rp_off(); hd_ok = 0; for (int i = 0; i < 18; i++) S.tl_rot[i] = i == 3; } pose = 0; return; }
    V3 ef = efwd(MEe), v = tl_left ? tl_v : MV, up = { 0, 0, 1 }, f; ef.z = 0; ef = vnorm(ef);
    if (!on) { on = 1; tb_up = up; tb_uv = tb_a = (V3){ 0, 0, 0 }; tb_f = tb_h = ef; tb_pv = v; hw = 0; dt = 0; }
    float vl = vlen(v); if (dt > .001f) { V3 a = vmul(vsub(v, tb_pv), 1.f / dt); float l = vlen(a); if (l > 90.f) a = vmul(a, 90.f / l); tb_a = vadd(tb_a, vmul(vsub(a, tb_a), f_clamp(dt * 11.f, 0.f, 1.f))); } tb_pv = v;
    f = v; f.z = 0; if (vdot(f, f) < 9.f) f = tb_h;                    /* de face dans le sens du vol */
    if (c_toile == 8 && g_now - tl_wt < 400000) f = vmul(tl_wn, -1.f);
    if (vdot(f, f) < .01f) f = ef; f = vnorm(f);
    V3 al = tb_a; al.z = 0; al = vsub(al, vmul(f, vdot(al, f)));       /* virage : il penche dedans */
    if (c_toile == 3) up = vnorm(vadd(vmul(tl_wn, .6f), ((V3){ 0, 0, .8f })));                      /* course sur le mur : pieds contre lui */
    else if (rp_st == 1 && c_toile != 8) { up = vnorm(vsub(rp_p, MP)); { float m = c_toile == 13 || c_toile == 15 ? -.75f : .5f; if (up.z < m) up.z = m; }   /* tire vers un point : tete la premiere, meme vers le bas */ up = vnorm(vadd(vadd(vmul(up, .85f), ((V3){ 0, 0, .15f })), vmul(al, .006f))); }   /* le corps pend au bout de la toile */
    else if (c_toile == 5 || c_toile == 1 || c_toile == 9 || c_toile >= 18) up = vnorm(vadd(vadd(up, vmul(f, .006f * vl)), vmul(al, .014f)));
    if (c_toile == 7 && pose != 7) pos_set(ME, MP, head_of(f));                  /* a la reception le vrai perso regarde ou il va */
    for (int i = 0; i < 2; i++) { float h = dt * .5f; tb_uv = vmul(vadd(tb_uv, vmul(vsub(up, tb_up), 81.f * h)), 1.f / (1.f + 11.5f * h)); tb_up = vnorm(vadd(tb_up, vmul(tb_uv, h))); }   /* ressort : il depasse un peu, puis revient */
    float k = f_clamp(dt * 7.f, 0.f, 1.f);
    if (vdot(f, tb_h) < -.9f) f = vnorm(vadd(f, vmul(tl_x(f, ((V3){ 0, 0, 1 })), .5f)));            /* demi-tour : passe par un cote */
    if (c_toile != 12 || rp_st == 1) tb_h = vnorm(vadd(tb_h, vmul(vsub(f, tb_h), k)));             /* salto arriere : il recule sans se retourner */
    V3 r = tl_x(tb_h, ((V3){ 0, 0, 1 })); r = vsub(r, vmul(tb_up, vdot(r, tb_up))); if (vdot(r, r) < .01f) r = tl_x(ef, tb_up); r = vnorm(r); tb_f = vnorm(tl_x(tb_up, r));
    /* du monde au repere du perso : x droite, y devant, z haut */
    V3 er = { ef.y, -ef.x, 0 }, c[3] = { r, tb_f, tb_up }; float m[3][3];
    for (int j = 0; j < 3; j++) { m[0][j] = vdot(er, c[j]); m[1][j] = vdot(ef, c[j]); m[2][j] = c[j].z; }
    float q[4], tr = m[0][0] + m[1][1] + m[2][2];
    if (tr > 0.f) { float s = f_sqrt(tr + 1.f) * 2.f; q[3] = .25f * s; q[0] = (m[2][1] - m[1][2]) / s; q[1] = (m[0][2] - m[2][0]) / s; q[2] = (m[1][0] - m[0][1]) / s; }
    else { int i = m[1][1] > m[0][0] ? 1 : 0; if (m[2][2] > m[i][i]) i = 2; int j = (i + 1) % 3, h = (j + 1) % 3; float s = f_sqrt(m[i][i] - m[j][j] - m[h][h] + 1.f) * 2.f;
        q[i] = .25f * s; q[3] = (m[h][j] - m[j][h]) / s; q[j] = (m[j][i] + m[i][j]) / s; q[h] = (m[h][i] + m[i][h]) / s; }
    float *o = S.tl_rot; for (int i = 0; i < 4; i++) o[i] = q[i];
    /* force ressentie (17 : pesanteur du plugin, nulle en chute) + vent */
    V3 F = vadd(vmul(vadd(tb_a, ((V3){ 0, 0, 17.f })), -1.f / 45.f), vmul(v, -vl / 3600.f)); { float l = vlen(F); if (l > 1.4f) F = vmul(F, 1.4f / l); }
    o[4] = vdot(F, er); o[5] = vdot(F, ef); o[6] = F.z;
    if (c_toile == 3 || c_toile == 8) { V3 g = vsub(v, vmul(tl_wn, vdot(v, tl_wn))); float c = vlen(g) / (c_toile == 3 ? 3.6f : 1.9f); ph += dt * (c > 3.f ? 3.f : c); if (ph >= 1.f) ph -= 1.f; }     /* pas cales sur la distance, 3 foulees par seconde au plus */
    else { float g = f_clamp(.5f + (vl > 1.f ? v.z / vl : 0.f) * .62f, .001f, .999f); ph = pose != c_toile && !tl_bal() ? g : ph + (g - ph) * f_clamp(dt * 10.f, 0.f, 1.f); }   /* pente du vol */
    pose = c_toile; o[7] = ph;
    int tient = rp_st == 1 && (tl_bal() || c_toile == 1 || c_toile == 9 || c_toile == 13 || c_toile == 15 || c_toile >= 18); float sg = tl_g() ? -1.f : 1.f;
    hw += ((tient ? sg : 0.f) - hw) * f_clamp(dt * 18.f, 0.f, 1.f); if (tient) hd_lit(sg < 0.f); if (tient) { V3 u = vnorm(vsub(rp_p, vadd(epos(MEe), vmul(tb_up, .5f)))); o[8] = vdot(u, er); o[9] = vdot(u, ef); o[10] = u.z; } o[11] = hw;
    {   /* jambes en l'air : elles vivent toujours. Deux rythmes meles, le mollet suit la cuisse en retard, gauche et droite decalees */
        static float jt; float g = c_toile == 3 || c_toile == 7 || c_toile == 8 ? 0.f : c_toile == 4 || c_toile == 11 || c_toile == 12 ? .3f : 1.f; jt += dt * (.85f + .006f * vl); if (jt > 628.3f) jt -= 628.3f;
        for (int i = 0; i < 2; i++) { float a = jt * 3.1f + (float)i * 2.5f, b = jt * 1.9f + (float)i * 1.3f; o[i ? 22 : 17] = g * (.2f * f_sin(a) + .1f * f_sin(b)); o[i ? 23 : 21] = g * (.3f * f_sin(a - 1.1f) + .14f * f_sin(b - .8f) - .06f); }
    }
    o[12] = c_toile == 8; if (c_toile == 8) {                        /* mur : un rayon par image, chaque membre a son tour */
        li = (li + 1) & 3; V3 b = vadd(MP, vadd(vmul(r, li & 1 ? .22f : -.22f), ((V3){ 0, 0, li < 2 ? .75f : -.5f }))), h; wl[li] = los(b, vadd(b, vmul(tb_f, 1.3f)), 0x13, ME, &h, 0) ? vdot(vsub(h, b), tb_f) : 9.f;
        for (int i = 0; i < 4; i++) o[13 + i] = wl[i];
    } else wl[0] = wl[1] = wl[2] = wl[3] = 9.f;
}
/* ---- les crochets : le point solide le plus proche du centre de l'ecran. Le regard part de la camera, la toile du perso : les deux doivent voir le point. ---- */
static u64 hk_on, hk_t, hk_ok;         /* derniere demande du plugin, apparition du crochet, derniere fois qu'il a ete vu */
static int hk_ne;                       /* normale du mur vise ; aretes trouvees (banc) */
static V3 hk_s; static int hk_see;                /* le vrai point, celui qu'on dessine (il glisse de l'un a l'autre) */
static int hk_have(void) { return hk_see && g_now - hk_ok < 400000; }
static int hk_try(V3 c, V3 d, V3 *p)                    /* 1 : on peut s'accrocher la */
{
    V3 h, m = vadd(MP, ((V3){ 0, 0, .8f })); if (!los(vadd(c, vmul(d, .5f)), vadd(c, vmul(d, 80.f)), 0x13, ME, &h, 0)) return 0;
    V3 n = los_n, w = vsub(h, MP); float l = vlen(w); if (l < 6.f || l > 72.f) return 0;
    if (w.z < 3.f && d.z > -.38f) return 0;               /* plus bas que lui : seulement s'il regarde vraiment vers le bas */
    if (w.z < 3.f && !tl_left) return 0;                  /* et jamais depuis le sol */
    w = vsub(h, m); l = vlen(w); if (los(m, vadd(m, vmul(w, (l - .8f) / l)), 0x13, ME, 0, 0)) return 0;
    *p = h; hk_n = n; return 1;
}
/* l'arete : du point touche on longe la facade (vers le haut, puis vers les cotes) jusqu'a l'endroit ou il n'y a plus de mur. 1 rayon par essai, 2 essais par image. */
static V3 ed_p, ed_n, ed_d; static float ed_a, ed_b; static int ed_k, ed_i;      /* ed_k : 0 rien, 1 haut, 2 et 3 cotes ; ed_i : pas de dichotomie */
static int ed_mur(float s) { V3 q = vadd(ed_p, vadd(vmul(ed_n, .9f), vmul(ed_d, s))); return los(q, vsub(q, vmul(ed_n, 2.f)), 0x13, ME, 0, 0); }
static void ed_dir(void)
{
    float d = vlen(vsub(ed_p, MP)); ed_i = 0; ed_a = 0.f;
    if (ed_k == 1) { ed_d = (V3){ 0, 0, 1 }; ed_b = f_clamp(d * .55f, 6.f, 32.f); }
    else { ed_d = tl_x(ed_n, ((V3){ 0, 0, 1 })); if (ed_k == 3) ed_d = vmul(ed_d, -1.f); ed_b = f_clamp(d * .3f, 4.f, 14.f); }
}
static int ed_start(V3 p)                               /* 0 : pas une facade (toit, sol) */
{
    ed_n = hk_n; ed_n.z = 0.f; float l = vlen(ed_n); if (l < .7f) return 0;
    ed_n = vmul(ed_n, 1.f / l); ed_p = p; ed_k = 1; ed_dir(); return 1;
}
static int ed_step(V3 *p)                               /* 1 : fini, *p = arete, ou le point de depart s'il n'y en a pas */
{
    if (ed_i == 0) { if (ed_mur(ed_b)) { if (++ed_k > 3) { ed_k = 0; *p = ed_p; return 1; } ed_dir(); } else ed_i = 1; return 0; }
    float m = (ed_a + ed_b) * .5f; if (ed_mur(m)) ed_a = m; else ed_b = m;
    if (++ed_i < 8) return 0;
    V3 e = vadd(ed_p, vadd(vmul(ed_d, ed_a), vmul(ed_n, .1f))), o = vadd(MP, ((V3){ 0, 0, .8f })), w = vsub(e, o); float l = vlen(w); ed_k = 0;
    *p = l > 6.f && l < 90.f && !los(o, vadd(o, vmul(w, (l - .8f) / l)), 0x13, ME, 0, 0) ? e : ed_p; hk_ne += p->z != ed_p.z || p->x != ed_p.x || p->y != ed_p.y; return 1;
}
static void hk_find(void)
{
    /* droite, haut (tangentes) : du centre vers les bords, plus loin vers le haut */
    static const float O[][2] = { { 0, 0 }, { 0, .08f }, { -.09f, .03f }, { .09f, .03f }, { 0, .17f }, { -.13f, .14f }, { .13f, .14f }, { -.22f, .05f }, { .22f, .05f }, { 0, .28f }, { -.24f, .22f }, { .24f, .22f },
        { -.38f, .1f }, { .38f, .1f }, { 0, .42f }, { -.36f, .36f }, { .36f, .36f }, { -.58f, .2f }, { .58f, .2f }, { 0, .65f }, { -.6f, .5f }, { .6f, .5f }, { -.9f, .35f }, { .9f, .35f } };
    static int i, bi; static V3 bp; static u64 t0; float dt = (float)(g_now - t0) * 1e-6f; t0 = g_now;
    if (!hk_on || g_now - hk_on > 1500000 || S.open || drv()) { hk_see = 0; i = 0; bi = -1; ed_k = 0; return; }
    V3 c = cam_pos(), d = cam_dir(), r = tl_x(d, ((V3){ 0, 0, 1 })), u; if (vdot(r, r) < .001f) return; r = vnorm(r); u = tl_x(r, d);
    int fini = 0; if (ed_k) { for (int k = 0; k < 3 && !fini; k++) fini = ed_step(&bp); }
    if (i == 0 && !ed_k) bi = -1;
    for (int k = 0; k < 4 && !fini && !ed_k && bi < 0 && i < NEL(O); k++, i++) if (hk_try(c, vnorm(vadd(d, vadd(vmul(r, O[i][0]), vmul(u, O[i][1])))), &bp)) { bi = i; if (!ed_start(bp)) fini = 1; break; }    /* 4 rayons par image, 6 images au pire */
    static u64 he; static int ne; int ar = hk_ne != ne; ne = hk_ne; if (fini && ar) he = g_now;
    if (fini && !ar && hk_see && g_now - he < 600000 && vlen(vsub(hk_p, MP)) > 6.f) { hk_ok = g_now; i = 0; fini = 0; }      /* plein mur juste apres une arete : on garde l'arete, sinon le crochet sautille */
    else if (fini) { if (!hk_see) { hk_s = bp; hk_t = g_now; } else if (vlen(vsub(bp, hk_p)) > 12.f) hk_t = g_now; hk_p = bp; hk_ok = g_now; hk_see = 1; i = 0; }
    else if (!ed_k && i >= NEL(O)) i = 0;
    if (hk_see && g_now - hk_ok > 400000) hk_see = 0;
    if (hk_see) { V3 e = vsub(hk_p, hk_s); hk_s = vlen(e) > 45.f ? hk_p : vadd(hk_s, vmul(e, f_clamp(dt * 16.f, 0.f, 1.f))); }
}
/* Toile active et a pied : L1, L2, R2 sont a elle (ch_pad) et l'arme est rangee. Sinon le jeu degaine sur L2 et le vol s'arrete. */
static void tl_arme(void)
{
    static u64 t; if (!hk_on || g_now - hk_on > 1500000 || drv()) { tl_seul = 0; return; } tl_seul = 60;
    if (g_now - t > 200000) { t = g_now; if (!w_unarmed(w_cur())) NC(0x717ebc0ull, ME, 0xa2719263u, 1, 0, 1, 1, 0); }
}
