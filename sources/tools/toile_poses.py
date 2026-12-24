# toile_poses.py : nos 10 poses de balancement (dessinees a la main, aucun fichier d'un autre jeu) -> clip 119 ajoute a emotes.bin
#   + rt/krm_toile_seg.h (decoupe du clip). Usage : python toile_poses.py <emotes.bin 118 clips> <sortie.bin> <seg.h> [apercu.png]
# Repere du corps : +X droite, +Y devant, +Z haut. Axe X d'un os = vers l'os suivant, Y = cote ou plie le coude (genou : cote oppose).
import struct, sys, numpy as np
SRC, OUT, SEG = sys.argv[1:4]
FPS = 15
b = open(SRC, 'rb').read()
mg, n = struct.unpack_from('<4sI', b); assert mg == b'KEMO' and n == 118
offs = list(struct.unpack_from('<%dI' % n, b, 8)) + [len(b)]
A = np.array
def qm(a, c):
    ax, ay, az, aw = a; bx, by, bz, bw = c
    return A([aw*bx+ax*bw+ay*bz-az*by, aw*by-ax*bz+ay*bw+az*bx, aw*bz+ax*by-ay*bx+az*bw, aw*bw-ax*bx-ay*by-az*bz])
def qc(a): return A([-a[0], -a[1], -a[2], a[3]])
def qr(q, v): return qm(qm(q, A([*v, 0.])), qc(q))[:3]
def nz(v): v = A(v, float); return v / np.linalg.norm(v)
def rot(axe, deg):
    r = np.radians(deg) / 2; v = {'x': (1, 0, 0), 'y': (0, 1, 0), 'z': (0, 0, 1)}[axe]
    return A([*(np.sin(r) * A(v)), np.cos(r)])
def mat2q(m):
    K = A([[m[0,0]-m[1,1]-m[2,2], m[0,1]+m[1,0], m[0,2]+m[2,0], m[2,1]-m[1,2]],
           [0, m[1,1]-m[0,0]-m[2,2], m[1,2]+m[2,1], m[0,2]-m[2,0]], [0, 0, m[2,2]-m[0,0]-m[1,1], m[1,0]-m[0,1]], [0, 0, 0, m[0,0]+m[1,1]+m[2,2]]])
    K = K + np.triu(K, 1).T
    return np.linalg.eigh(K)[1][:, -1]
def cadre(x, z):                                      # os oriente : X = direction, Z = axe de la charniere (meme axe pour bras et avant-bras : jamais de demi-tour)
    x = nz(x); z = A(z, float); z = nz(z - x * z.dot(x)); return mat2q(np.stack([x, np.cross(z, x), z], 1))
def charniere(d):                                     # coude : perpendiculaire au plan du bras ; bras presque tendu : pli vers l'avant
    h, f = nz(d[0]), nz(d[1]); pli = f - h * f.dot(h)
    if np.linalg.norm(pli) < .3: pli = A([0, 1., 0]) if abs(h[1]) < .8 else A([0, 0, 1.])
    return tuple(nz(np.cross(h, pli)))
# --- pose debout de reference : "Fireball" image 69, liste des 66 os comprise
c = b[offs[17]:offs[18]]; nb = struct.unpack_from('<H', c, 8)[0]; nfr = struct.unpack_from('<H', c, 4)[0]; assert nb == 66 and nfr == 133
ent = c[52:52 + 28 * nb]; par = [struct.unpack_from('<h', ent, 28 * i + 8)[0] for i in range(nb)]
N = np.frombuffer(c, '<i2', nb * 4, 52 + 28 * nb + 69 * nb * 8).reshape(nb, 4) / 32767.; N = N / np.linalg.norm(N, axis=1)[:, None]
# --- une pose : p bascule du bassin (+ = en arriere), dos, cou, bras et jambes en directions (bras : repere du torse, jambes : du bassin)
def P(p=0, dos=0, cou=0, rd=((.18, 0, -1), (.1, .2, -1)), rg=((-.18, 0, -1), (-.1, .2, -1)), jd=((.08, 0, -1), (.05, -.12, -1)), jg=((-.08, 0, -1), (-.05, -.12, -1)), pied=35, vr=0, sol=0):
    return dict(p=p, dos=dos, cou=cou, rd=(*rd, charniere(rd)), rg=(*rg, charniere(rg)), jd=jd, jg=jg, pied=pied, vr=vr, sol=sol)
def miroir(k):
    m = lambda d: tuple((-v[0], v[1], v[2]) for v in d[:2]) + tuple((v[0], -v[1], -v[2]) for v in d[2:])   # un axe se reflete a l'envers
    r = dict(k); r['rd'], r['rg'], r['jd'], r['jg'], r['vr'] = m(k['rg']), m(k['rd']), m(k['jg']), m(k['jd']), -k['vr']; return r
def arc(u, v, t):                                     # d'une direction a l'autre a vitesse egale
    u, v = nz(u), nz(v); w = np.arccos(np.clip(u.dot(v), -1, 1))
    return tuple(u) if w < 1e-4 else tuple(nz(np.sin((1 - t) * w) * u + np.sin(t * w) * v))
def mel(a, c, t):
    r = {}
    for k in a:
        if k in ('rd', 'rg', 'jd', 'jg'): r[k] = tuple(arc(u, v, t) for u, v in zip(a[k], c[k]))
        else: r[k] = a[k] * (1 - t) + c[k] * t
    return r
def corps(k):
    Q = np.zeros((66, 4)); bas = qm(rot('z', k['vr']), rot('x', k['p'])); Q[0] = qm(bas, N[0]); Q[1] = qm(bas, N[1]); T = bas
    for i in range(2, 9): T = qm(T, rot('x', k['dos'] / 7)); Q[i] = qm(T, N[i])
    cou = T
    for i in (9, 10, 11): cou = qm(cou, rot('x', k['cou'] / 3)); Q[i] = qm(cou, N[i])
    for cl, d, s in ((12, k['rg'], 1), (39, k['rd'], -1)):
        h, f = nz(d[0]), nz(d[1])
        leve = max(0., h[2] + .2) * 22                 # epaule qui monte avec le bras
        Q[cl] = qm(qm(T, rot('y', s * leve)), N[cl])
        Q[cl + 1] = qm(T, cadre(h, d[2])); Q[cl + 2] = qm(T, cadre(f, d[2])); rel = qm(Q[cl + 2], qc(N[cl + 2]))
        for i in range(cl + 3, cl + 23): Q[i] = qm(rel, N[i])
    for cu, d in ((35, k['jg']), (62, k['jd'])):
        Q[cu] = qm(bas, cadre(d[0], (1, 0, 0))); Q[cu + 1] = qm(bas, cadre(d[1], (1, 0, 0))); rel = qm(Q[cu + 1], qc(N[cu + 1]))   # genou : charniere gauche-droite
        pp = qm(rel, rot('x', -k['pied']))             # pointe tendue
        for i in (cu + 2, cu + 3): Q[i] = qm(pp, N[i])
    z = 0.
    if k['sol']:                                       # pieds au sol : le bassin descend d'autant
        bas_z = min(sum(.43 * qr(Q[i], (1, 0, 0))[2] for i in (cu, cu + 1)) for cu in (35, 62)); z = -(.84 + bas_z) * k['sol']
    return Q / np.linalg.norm(Q, axis=1)[:, None], A([0, 0, z])
# --- les dessins
HAUT = ((.12, .3, 1), (-.05, .22, 1)); TRAINE = ((-.6, -.35, -.75), (-.45, .05, -.9))
bal = P(-14, 6, 12, HAUT, TRAINE, ((.1, .85, -.5), (.02, -.5, -.86)), ((-.08, -.28, -.95), (-.05, -.62, -.78)))
bal2 = P(-6, 10, 8, HAUT, ((-.7, -.2, -.68), (-.55, .2, -.8)), ((.12, .95, -.3), (.03, -.3, -.95)), ((-.1, -.1, -1), (-.05, -.5, -.86)))
jam = P(28, -10, -14, ((.16, .45, .9), (-.14, .35, .93)), ((-.16, .55, .84), (.14, .42, .9)), ((.12, .92, -.35), (.06, .8, -.6)), ((-.12, .75, -.6), (-.06, .5, -.85)))
jam2 = P(36, -12, -18, ((.16, .5, .87), (-.12, .4, .9)), ((-.16, .6, .8), (.12, .46, .88)), ((.12, .97, -.15), (.06, .92, -.35)), ((-.12, .88, -.42), (-.06, .7, -.7)))
arme = P(-8, 4, 6, ((.5, -.25, -.7), (.15, .75, .35)), ((-.7, .1, -.5), (-.55, .4, -.6)), ((.1, .45, -.88), (.03, -.5, -.86)), ((-.1, -.15, -1), (-.05, -.55, -.8)), vr=-14)
tir = P(-4, 2, -8, ((.14, .8, .62), (.04, .8, .62)), ((-.75, -.35, -.45), (-.6, -.1, -.75)), ((.1, .7, -.7), (.03, -.45, -.9)), ((-.1, -.25, -.95), (-.05, -.6, -.8)), vr=12)
ouv = P(-10, -8, -6, ((.95, .05, .28), (.85, .2, .5)), ((-.95, .05, .28), (-.85, .2, .5)), ((.18, .6, -.75), (.08, -.45, -.88)), ((-.15, -.2, -.96), (-.08, -.6, -.8)))
ouv2 = P(-14, -10, -4, ((.95, .12, .1), (.88, .25, .35)), ((-.95, .0, .42), (-.82, .15, .6)), ((.18, .5, -.83), (.08, -.55, -.83)), ((-.15, -.3, -.93), (-.08, -.68, -.73)))
boule = P(0, -32, -30, ((.35, .75, -.55), (-.3, .8, -.5)), ((-.35, .75, -.55), (.3, .8, -.5)), ((.14, .9, .42), (.05, -.55, -.83)), ((-.14, .9, .42), (-.05, -.55, -.83)))
croix = P(0, 14, 8, ((1, .0, .15), (1, .1, .25)), ((-1, .0, .15), (-1, .1, .25)), ((.1, .1, -1), (.05, -.15, -1)), ((-.12, .75, -.65), (-.05, -.4, -.9)))
assis = P(6, -14, -6, ((.9, .1, .1), (.35, .45, .9)), ((-.9, .1, .0), (-.45, .4, .85)), ((.2, .9, .12), (.05, -.35, -.93)), ((-.2, .85, -.2), (-.08, -.55, -.83)))
etire = P(0, 16, 10, ((.55, -.1, .85), (.4, .1, .92)), ((-.6, -.1, .8), (-.45, .1, .9)), ((.06, -.05, -1), (.04, -.14, -1)), ((-.08, .1, -1), (-.04, -.3, -.95)), 55)
renv = P(0, 10, 14, ((.95, .15, .1), (.85, .4, .3)), ((-.95, .1, .2), (-.9, .3, .25)), ((.1, .05, -1), (.05, -.2, -1)), ((-.14, .7, -.7), (-.05, -.45, -.9)), 50)
recul = P(14, 26, 30, ((.5, .3, .9), (.3, -.1, 1)), ((-.5, .3, .9), (-.3, -.1, 1)), ((.1, .5, -.86), (.05, -.3, -.95)), ((-.1, .35, -.94), (-.05, -.5, -.86)), 50)
arque = P(0, 30, 34, ((.7, -.1, .75), (.45, -.35, .85)), ((-.7, -.1, .75), (-.45, -.35, .85)), ((.1, -.2, -1), (.05, -.55, -.84)), ((-.1, -.05, -1), (-.05, -.4, -.92)), 55)
zip1 = P(-6, 4, 14, ((.1, .22, 1), (-.02, .12, 1)), ((-.1, .3, 1), (.02, .16, 1)), ((.08, .1, -1), (.04, -.3, -.95)), ((-.08, -.12, -1), (-.04, -.45, -.9)), 55)
zip2 = P(-9, 6, 16, ((.1, .2, 1), (-.02, .1, 1)), ((-.1, .28, 1), (.02, .14, 1)), ((.08, -.1, -1), (.04, -.42, -.9)), ((-.08, .12, -1), (-.04, -.3, -.95)), 55)
etoile = P(-78, 16, 34, ((.85, -.1, .3), (.6, .25, .75)), ((-.85, -.1, .3), (-.6, .25, .75)), ((.35, .05, -.94), (.2, -.6, -.78)), ((-.35, .05, -.94), (-.2, -.6, -.78)), 45)
etoile2 = P(-84, 20, 36, ((.88, -.15, .15), (.7, .2, .68)), ((-.85, -.05, .42), (-.55, .2, .8)), ((.4, .0, -.92), (.22, -.5, -.84)), ((-.33, .1, -.94), (-.18, -.68, -.7)), 45)
def vrille(k, a, v): r = dict(k); r['p'] = k['p'] + a; r['vr'] = v; return r
def tourne(k, a): r = dict(k); r['p'] = k['p'] + a; return r
piq = P(-128, 6, 34, ((.32, -.35, -.88), (.22, -.2, -.95)), ((-.32, -.35, -.88), (-.22, -.2, -.95)), ((.05, -.05, -1), (.03, -.12, -1)), ((-.05, -.05, -1), (-.03, -.2, -1)), 55)
piq2 = P(-133, 8, 36, ((.4, -.38, -.83), (.3, -.24, -.92)), ((-.4, -.38, -.83), (-.3, -.24, -.92)), ((.05, -.1, -1), (.03, -.22, -1)), ((-.05, .0, -1), (-.03, -.12, -1)), 55)
approche = P(-6, -6, 10, ((.8, .1, .1), (.6, .4, .4)), ((-.8, .1, .1), (-.6, .4, .4)), ((.2, .45, -.87), (.1, -.1, -1)), ((-.2, .35, -.9), (-.1, -.2, -1)), 10)
accroupi = P(-34, -18, 34, ((.4, .1, -.9), (.05, .5, -.86)), ((-.85, -.35, .2), (-.75, -.1, .6)), ((.35, .8, .1), (.05, -.45, -.89)), ((-.6, .75, -.1), (-.1, -.42, -.9)), 0, sol=1)
debout = P(-2, 0, 2, pied=0, sol=1)
mur = P(-10, 4, 16, ((.25, .3, .92), (.05, .45, .9)), ((-.5, .35, -.2), (-.2, .6, .75)), ((.3, .55, -.78), (.08, -.35, -.93)), ((-.35, .9, .1), (-.1, -.05, -1)), 0)
# numero : (nom, boucle, [(temps, pose)...])   les numeros sont ceux du plugin toile.lua
POSES = [('TIR', 0, [(0, arme), (.2, tir), (.4, tir)]),
         ('BALANCE', 1, [(0, bal), (.7, bal2), (1.4, bal)]),
         ('JAMBES', 1, [(0, jam), (.6, jam2), (1.2, jam)]),
         ('SALTO', 0, [(0, tourne(ouv, 0)), (.2, tourne(boule, 60)), (.5, tourne(boule, 235)), (.72, tourne(croix, 340)), (.87, tourne(croix, 360))]),
         ('CHUTE', 1, [(0, ouv), (.5, ouv2), (1.1, assis), (1.6, miroir(ouv2)), (2.2, ouv)]),
         ('PIQUE', 1, [(0, piq), (.4, piq2), (.8, piq)]),
         ('RECEPTION', 0, [(0, approche), (.2, approche), (.4, accroupi), (.55, accroupi), (.87, debout)]),
         ('MUR', 1, [(0, mur), (.4, miroir(mur)), (.8, mur)]),
         ('TIR_G', 0, None), ('BALANCE_G', 1, None),
         ('VRILLE', 0, [(0, ouv), (.25, vrille(etire, 55, 10)), (.65, vrille(etire, 150, 90)), (1.0, vrille(renv, 225, 190)), (1.35, vrille(assis, 315, 310)), (1.6, vrille(ouv, 360, 360))]),
         ('SALTO_ARR', 0, [(0, tourne(recul, 0)), (.22, tourne(arque, 50)), (.55, tourne(arque, 165)), (.85, tourne(boule, 285)), (1.05, tourne(ouv, 350)), (1.13, tourne(ouv, 360))]),
         ('ZIP', 1, [(0, zip1), (.3, zip2), (.6, zip1)]),
         ('ETOILE', 1, [(0, etoile), (.6, etoile2), (1.2, etoile)])]
for i, s in ((8, 0), (9, 1)): POSES[i] = (POSES[i][0], POSES[i][1], [(t, miroir(k)) for t, k in POSES[s][2]])
im, seg = [], []
for nom, boucle, cles in POSES:
    nf = int(round(cles[-1][0] * FPS)) + (0 if boucle else 1); seg.append((len(im), nf, boucle, nom))
    for f in range(nf):
        t = f / FPS; i = max(j for j in range(len(cles)) if cles[j][0] <= t + 1e-6); i = min(i, len(cles) - 2)
        u = min(1., (t - cles[i][0]) / (cles[i + 1][0] - cles[i][0]))
        if nom not in ('SALTO', 'VRILLE', 'SALTO_ARR'): u = u * u * (3 - 2 * u)
        im.append(corps(mel(cles[i][1], cles[i + 1][1], u)))
F = len(im)
q = np.stack([x[0] for x in im]); assert np.isfinite(q).all()
clip = struct.pack('<fHHHHHH9f', FPS, F, 0, 66, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1) + ent + np.round(q * 32767).astype('<i2').tobytes()
clip += b'\0' * (-len(clip) % 4) + np.stack([x[1] for x in im]).astype('<f4').tobytes(); assert len(clip) <= 0x31200
blobs = [b[offs[i]:offs[i + 1]] for i in range(118)] + [clip + b'\0' * (-len(clip) % 16)]
pos = 8 + 4 * 119; o2 = []; pad = -pos % 16; pos += pad
for x in blobs: o2.append(pos); pos += len(x) + (-len(x) % 16)
open(OUT, 'wb').write(struct.pack('<4sI119I', b'KEMO', 119, *o2) + b'\0' * pad + b''.join(x + b'\0' * (-len(x) % 16) for x in blobs))
open(SEG, 'w', newline='\n').write('/* genere par tools/toile_poses.py - ne pas editer */\n#define TL_CLIP 118   /* clip 119 de emotes.bin : nos poses de balancement */\n#define TL_N %d\n#define TL_FRAMES %d\nstatic const struct { uint8_t start, n, loop; } TL_SEG[TL_N] = {\n%s};\n' % (len(seg), F, ''.join('    { %d, %d, %d },   /* %d %s */\n' % (s, m, l, i + 1, nm) for i, (s, m, l, nm) in enumerate(seg))))
print(F, 'images', len(clip), 'octets', seg)
if len(sys.argv) > 4:                                  # apercu : bonshommes de profil (devant = droite) et de face
    from PIL import Image, ImageDraw
    LO = {1: .08, 12: .15, 39: .15, 13: .28, 40: .28, 14: .25, 41: .25, 15: .1, 42: .1, 35: .45, 62: .45, 36: .42, 63: .42, 37: .15, 64: .15, 38: .07, 65: .07, 9: .06, 10: .06, 11: .2}
    for i in range(2, 9): LO[i] = .06
    COL = {**{i: (220, 40, 60) for i in (39, 40, 41, 42, 62, 63, 64, 65)}, **{i: (40, 90, 220) for i in (12, 13, 14, 15, 35, 36, 37, 38)}}
    def segs(Q):
        fin = {0: A([0., 0, 0])}; R = []
        for i in [1] + list(range(2, 13)) + [39, 13, 14, 15, 40, 41, 42, 35, 36, 37, 38, 62, 63, 64, 65]:
            p = par[i]
            if i == 1: a = A([0., 0, 0])
            elif i in (35, 62): a = qr(qm(Q[0], qc(N[0])), ((-.1 if i == 35 else .1), 0, 0))
            else: a = fin[p]
            e = a + LO[i] * qr(Q[i], (1, 0, 0)); fin[i] = e; R.append((i, a, e))
        return R
    W, H, K = 150, 330, 78; cols = 8; img = Image.new('RGB', (W * cols + 90, H * len(seg)), 'white'); d = ImageDraw.Draw(img)
    for r, (s, m, l, nm) in enumerate(seg):
        d.text((4, r * H + 150), '%d %s' % (r + 1, nm), fill=0)
        for j in range(cols):
            Q, o = im[s + round(j * (m - 1) / (cols - 1))]
            for vue in (0, 1):
                cx, cy = 90 + j * W + 75, r * H + 82 + vue * 165
                if r == 6: d.line((cx - 60, cy + (.87 + .06) * K, cx + 60, cy + (.87 + .06) * K), fill=(180, 180, 180))
                for i, a, e in segs(Q):
                    a = a + o; e = e + o; ax = 1 if vue == 0 else 0
                    d.line((cx + a[ax] * K, cy - a[2] * K, cx + e[ax] * K, cy - e[2] * K), fill=COL.get(i, (30, 30, 30)), width=7 if i == 11 else 4)
    img.save(sys.argv[4])
