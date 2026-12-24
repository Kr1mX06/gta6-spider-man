/* ch_toile.h - plugin Toile, cote jeu. Des que le saut est fini, le jeu ecrase la vitesse posee par un script (essai du 24/12 : 28 m/s demandes, 19 puis 10 reels).
 * Tant que le plugin donne une vitesse et une pose, on la tient a chaque image et on rattrape l'ecart par la position (comme le super sprint), rayon devant : un mur arrete. */
static int c_toile;            /* ligne "Pose toile" : 0 = aucune */
static int tl_left;            /* images restantes : 0,2 s sans ordre du plugin = le jeu reprend la main */
static V3 tl_v, tl_r;          /* vitesse voulue, vitesse vraiment obtenue (rendue au plugin) */
static void tl_hold(V3 v) { if (!tl_left) tl_r = v; tl_v = v; tl_left = 12; }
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
    V3 st = vsub(vadd(ref, vmul(tl_v, dt)), MP); float l = vlen(st), m = vlen(tl_v) * dt + .05f;      /* ce qui manque depuis l'image d'avant */
    if (l > 3.f) { ref = MP; vel_set(ME, tl_v); return; }                                                  /* teleporte ailleurs : on repart de la */
    if (l > m) st = vmul(st, m / l);
    V3 ob = tl_v, np = MP;
    if (l > .02f) {
        int ok = tl_libre(st);
        if (!ok) {                                       /* mur de biais : on glisse le long au lieu de s'arreter net */
            V3 n = los_n; n.z = 0.f; float q = vlen(n), h = f_sqrt(st.x * st.x + st.y * st.y);
            if (q > .3f && h > .02f) { n = vmul(n, 1.f / q); float c = vdot(st, n); if (c < 0.f && -c < .82f * h) { V3 s2 = vsub(st, vmul(n, c * 1.02f)); if (tl_libre(s2)) { ok = 1; st = s2; float w = vdot(ob, n); if (w < 0.f) ob = vsub(ob, vmul(n, w)); } } }
        }
        if (!ok) { st.x = st.y = 0.f; ob.x = ob.y = 0.f; if (f_abs(st.z) < .005f || !tl_libre(st)) { st.z = 0.f; ob.z = 0.f; } }
        if (st.x != 0.f || st.y != 0.f || st.z != 0.f) { np = vadd(MP, st); NC(N_SETPOSN, ME, np, 1, 1, 1, 0.f); }
    }
    ref = np; tl_r = ob; vel_set(ME, ob);
}
/* ---- la toile et le corps ---- */
static int rp_st;              /* 0 rien, 1 accrochee, 2 decrochee (retombe) */
static V3 rp_p, rp_h; static u64 rp_t;
static V3 tb_up = { 0, 0, 1 }, tb_f = { 0, 1, 0 }, tb_h = { 0, 1, 0 };      /* corps dans le monde, lisse */
static V3 tl_x(V3 a, V3 b) { return (V3){ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static V3 rp_hand(void)        /* main levee, a peu pres : au bout du corps penche, du cote de la main qui tire */
{
    float s = c_toile == 9 || c_toile == 10 ? -.12f : c_toile == 3 ? 0.f : .12f;
    return vadd(vadd(epos(MEe), vmul(tb_up, .95f)), vmul(tl_x(tb_f, tb_up), s));
}
static void rp_set(V3 p) { rp_p = p; rp_t = g_now; rp_st = 1; }
static void rp_off(void) { if (rp_st == 1) { rp_h = rp_hand(); rp_t = g_now; rp_st = 2; } }
static void tl_body(void)
{
    static u64 t0; static int on, pose; float dt = (float)(g_now - t0) * 1e-6f; t0 = g_now; if (!S.tl_rot) return;
    if (!c_toile || drv()) { if (on) { on = 0; rp_off(); S.tl_rot[0] = S.tl_rot[1] = S.tl_rot[2] = 0; S.tl_rot[3] = 1; } pose = 0; return; }
    V3 ef = efwd(MEe), v = tl_left ? tl_v : MV, up = { 0, 0, 1 }, f; ef.z = 0; ef = vnorm(ef); if (!on) { on = 1; tb_up = up; tb_f = tb_h = ef; dt = 0; }
    f = v; f.z = 0; if (vdot(f, f) < 9.f) f = tb_h;                    /* de face dans le sens du vol */
    if (vdot(f, f) < .01f) f = ef; f = vnorm(f);
    if (rp_st == 1 && c_toile != 8) { up = vnorm(vsub(rp_p, MP)); { float m = c_toile == 13 ? -.75f : .5f; if (up.z < m) up.z = m; }   /* tire vers un point : tete la premiere, meme vers le bas */ up = vnorm(vadd(vmul(up, .85f), ((V3){ 0, 0, .15f }))); }   /* le corps pend au bout de la toile */
    if (c_toile == 7 && pose != 7) pos_set(ME, MP, head_of(f));                  /* a la reception le vrai perso regarde ou il va */
    pose = c_toile;
    float k = f_clamp(dt * 7.f, 0.f, 1.f); tb_up = vnorm(vadd(tb_up, vmul(vsub(up, tb_up), k)));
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
    for (int i = 0; i < 4; i++) S.tl_rot[i] = q[i];
}
/* ---- les crochets : le point solide le plus proche du centre de l'ecran. Le regard part de la camera, la toile du perso : les deux doivent voir le point. ---- */
static u64 hk_on, hk_t, hk_ok;         /* derniere demande du plugin, apparition du crochet, derniere fois qu'il a ete vu */
static V3 hk_n; static int hk_ne;                       /* normale du mur vise ; aretes trouvees (banc) */
static V3 hk_p, hk_s; static int hk_see;                /* le vrai point, celui qu'on dessine (il glisse de l'un a l'autre) */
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
