/* ch_fil.h - la toile du plugin : un cable de plusieurs brins, epais de pres, fin de loin, qui ondule au tir, se tend, puis pend au mur une fois lache. */
static u32 fil_org(const esp_cam *c, V3 w)               /* accroche au monde : le jeu replace le dessin avec la camera de l'image affichee */
{
    float ox, oy; u32 no = G32(DR_ORG(dr_ix) + 0x400); dr_org = -1; if (no >= 26 || !esp_proj(c, w, &ox, &oy)) return 0;
    float *q = (float *)(DR_ORG(dr_ix) + no * 0x20ull); q[0] = w.x; q[1] = w.y; q[2] = w.z; q[3] = q[4] = q[5] = q[6] = q[7] = 0; G32(DR_ORG(dr_ix) + 0x400) = no + 1; dr_org = (int)no; dr_ox = ox; dr_oy = oy; return 1;
}
static void fil_seg(const esp_cam *c, V3 a, V3 b, float ep, u32 rgb, int al)       /* ep : epaisseur en metres ; sous 1,3 point le trait palit au lieu de maigrir */
{
    float x0, y0, x1, y1; if (!esp_proj(c, a, &x0, &y0) || !esp_proj(c, b, &x1, &y1)) return;
    float z = -vdot(vsub(vmul(vadd(a, b), .5f), c->p), c->f), px = ep * c->sy * 1080.f / z; if (px < 1.3f) { al = (int)((float)al * (.35f + .5f * px)); px = 1.3f; } if (px > 16.f) px = 16.f;
    float dx = x1 - x0, dy = y1 - y0, l = f_sqrt(dx * dx + dy * dy); if (!(l > .0004f && l < 4.f)) return; float ux = dx / l, uy = dy / l * .5625f;
    dr_solid((x0 + x1) * .5f, (y0 + y1) * .5f, l * 1.004f, px / 2160.f * f_sqrt(ux * ux + uy * uy), f_atan2(-dy, dx), rgb, al);
}
static float fil_dec(float x) { return 1.f / (1.f + x * (1.f + x * (.5f + x * .1667f))); }      /* a peu pres exp(-x) */
#define FIL_N 18
static void rp_draw(void)
{
    static const float J[9] = { .2f, .9f, 1.7f, 2.3f, 3.2f, 3.9f, 4.6f, 5.5f, 6.4f }, JL[9] = { .8f, .5f, .95f, .6f, .75f, 1.f, .55f, .85f, .6f };
    esp_cam cam; if (!rp_st || S.open || !esp_view(&cam)) return;
    float t = (float)(g_now - rp_t) * 1e-6f, vie = 1.f, amp, mou, k = 1.f; V3 h = rp_st == 1 ? rp_hand() : rp_h, e = rp_p, z = { 0, 0, 1 };
    if (rp_st == 1) { k = t / .13f; if (k < 1.f) e = vadd(h, vmul(vsub(rp_p, h), k)); else k = 1.f; amp = .42f * fil_dec(6.f * t); mou = .035f * fil_dec(3.f * t); }
    else { vie = 1.f - t / 1.3f; if (vie <= 0.f) return; vie = f_sqrt(vie); amp = .12f; mou = .03f + .10f * t; }
    V3 w = vsub(e, h), n1, n2, P[FIL_N + 1], Q[2][FIL_N + 1]; float L = vlen(w); if (!(L > .3f && L < 260.f)) return; w = vmul(w, 1.f / L);
    n1 = tl_x(w, f_abs(w.z) > .95f ? ((V3){ 1, 0, 0 }) : z); n1 = vnorm(n1); n2 = tl_x(w, n1);
    for (int i = 0; i <= FIL_N; i++) {
        float s = (float)i / FIL_N; s = s * s * .55f + s * .45f;                               /* points serres pres de la main, la ou on regarde */
        float d = s * L, c = s * (1.f - s) * 4.f, a = s * 13.f - t * 34.f, b = (float)i * 1.9f; V3 q = vadd(vadd(h, vmul(w, d)), vadd(vmul(n1, amp * c * f_cos(a)), vmul(n2, amp * c * f_sin(a)))); q.z -= mou * L * c;
        P[i] = q; V3 o = vadd(vmul(n1, .045f * f_cos(b)), vmul(n2, .045f * f_sin(b))); Q[0][i] = vadd(q, o); Q[1][i] = vsub(q, vmul(o, .8f));
    }
    fil_org(&cam, rp_st == 1 ? epos(MEe) : rp_p);
    for (int i = 0; i < FIL_N; i++) fil_seg(&cam, P[i], P[i + 1], .055f, 0x15181e, (int)(70.f * vie));                                 /* ombre */
    for (int i = 0; i < FIL_N; i++) fil_seg(&cam, P[i], P[i + 1], .030f, i & 1 ? 0xb9bec6 : 0xd6dae0, (int)(205.f * vie));              /* coeur, gris casse */
    for (int j = 0; j < 2; j++) for (int i = 0; i < FIL_N; i++) fil_seg(&cam, Q[j][i], Q[j][i + 1], .012f, (i + j) % 3 ? 0x9aa1ab : 0xf1f3f6, (int)((j ? 120.f : 165.f) * vie));   /* brins enroules */
    if (k < 1.f) { dr_org = -1; return; }
    fil_org(&cam, rp_p); float g = rp_st == 1 ? f_clamp((t - .13f) * 9.f, 0.f, 1.f) : 1.f; V3 m = vadd(rp_p, vmul(rp_n, .05f)), u = tl_x(rp_n, f_abs(rp_n.z) > .9f ? ((V3){ 1, 0, 0 }) : z), v, E[9]; u = vnorm(u); v = tl_x(u, rp_n);
    for (int i = 0; i < 9; i++) { E[i] = vadd(m, vmul(vadd(vmul(u, f_cos(J[i])), vmul(v, f_sin(J[i]))), JL[i] * 1.1f * g)); fil_seg(&cam, m, E[i], .022f, 0xc6cbd2, (int)(190.f * vie)); }      /* la toile ecrasee sur le mur */
    for (int i = 0; i < 8; i++) fil_seg(&cam, vadd(m, vmul(vsub(E[i], m), .55f)), vadd(m, vmul(vsub(E[i + 1], m), .5f)), .014f, 0xaeb4bd, (int)(160.f * vie));
    dr_org = -1;
}

/* le crochet : une petite toile d'araignee ronde posee sur le mur, la ou R2 va s'accrocher */
static void hk_draw(void)
{
    static const float C[13] = { 1.f, .866f, .5f, 0.f, -.5f, -.866f, -1.f, -.866f, -.5f, 0.f, .5f, .866f, 1.f };
    esp_cam cam; float x, y, ox, oy; if (!hk_see || S.open || !esp_view(&cam) || !esp_proj(&cam, hk_s, &x, &y) || x < 0.f || x > 1.f || y < 0.f || y > 1.f) return;
    float t = (float)(g_now - hk_t) * 1e-6f, k = t < .18f ? 1.f + (.18f - t) * 5.f : 1.f, d = vlen(vsub(hk_s, MP)), R = f_clamp(.021f - d * .00008f, .012f, .021f) * k;   /* il se referme en apparaissant */
    u32 no = G32(DR_ORG(dr_ix) + 0x400); dr_org = -1;
    if (no < 26 && esp_proj(&cam, hk_s, &ox, &oy)) { float *q = (float *)(DR_ORG(dr_ix) + no * 0x20ull); q[0] = hk_s.x; q[1] = hk_s.y; q[2] = hk_s.z; q[3] = q[4] = q[5] = q[6] = q[7] = 0; G32(DR_ORG(dr_ix) + 0x400) = no + 1; dr_org = (int)no; dr_ox = ox; dr_oy = oy; }
    int sw = c_espw; float X = R * .5625f;
#define HK_S(i) C[((i) + 9) % 12]
    for (int p = 0; p < 2; p++) {                                                          /* contour sombre, puis clair */
        u32 c = p ? 0xffffff : 0x101218; int a = p ? 245 : 120; c_espw = p ? 4 : 8;
        for (int i = 0; i < 12; i++) esp_line(x + X * C[i], y + R * HK_S(i), x + X * C[i + 1], y + R * HK_S(i + 1), c, a);
    }
    c_espw = 3;
    for (int i = 0; i < 6; i += 2) esp_line(x + X * C[i], y + R * HK_S(i), x + X * C[i + 6], y + R * HK_S(i + 6), 0xe2263a, 235);                 /* rayons rouges */
    for (int i = 0; i < 12; i += 2) esp_line(x + X * .5f * C[i], y + R * .5f * HK_S(i), x + X * .5f * C[(i + 2) % 12], y + R * .5f * HK_S(i + 2), 0xe2263a, 210);
    c_espw = sw; dr_org = -1;
}

