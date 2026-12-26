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
def P(p=0, dos=0, cou=0, rd=((.18, 0, -1), (.1, .2, -1)), rg=((-.18, 0, -1), (-.1, .2, -1)), jd=((.08, 0, -1), (.05, -.12, -1)), jg=((-.08, 0, -1), (-.05, -.12, -1)), pied=35, vr=0, sol=0, tw=0, lat=0):
    return dict(p=p, dos=dos, cou=cou, rd=(*rd, charniere(rd)), rg=(*rg, charniere(rg)), jd=jd, jg=jg, pied=pied, vr=vr, sol=sol, tw=tw, lat=lat)
def miroir(k):
    m = lambda d: tuple((-v[0], v[1], v[2]) for v in d[:2]) + tuple((v[0], -v[1], -v[2]) for v in d[2:])   # un axe se reflete a l'envers
    r = dict(k); r['rd'], r['rg'], r['jd'], r['jg'], r['vr'] = m(k['rg']), m(k['rd']), m(k['jg']), m(k['jd']), -k['vr']; r['tw'], r['lat'] = -k['tw'], -k['lat']; return r
def arc(u, v, t):                                     # d'une direction a l'autre a vitesse egale
    u, v = nz(u), nz(v); w = np.arccos(np.clip(u.dot(v), -1, 1))
    return tuple(u) if w < 1e-4 else tuple(nz(np.sin((1 - t) * w) * u + np.sin(t * w) * v))
def mel(a, c, t):
    r = {}
    for k in a:
        if k in ('rd', 'rg', 'jd', 'jg'): r[k] = tuple(arc(u, v, t) for u, v in zip(a[k], c[k]))
        else: r[k] = a[k] * (1 - t) + c[k] * t
    return r
def courbe(cles, boucle, t):                          # courbe lisse par toutes les cles : aucun arret aux cles, contrairement au fondu cle a cle
    T = [c[0] for c in cles]; n = len(cles); i = max(j for j in range(n) if T[j] <= t + 1e-6); i = min(i, n - 2); h = T[i + 1] - T[i]; u = min(1., (t - T[i]) / h)
    def val(f):
        V = [A(f(c[1]), float) for c in cles]
        def tan(j):
            if 0 < j < n - 1: return (V[j + 1] - V[j - 1]) / (T[j + 1] - T[j - 1])
            if boucle & 1: return (V[1] - V[n - 2]) / (T[1] - T[0] + T[n - 1] - T[n - 2])
            return (V[1] - V[0]) / (T[1] - T[0]) if j == 0 else V[0] * 0
        a, b, m0, m1 = V[i], V[i + 1], tan(i) * h, tan(i + 1) * h; return a + u * (m0 + u * (3 * (b - a) - 2 * m0 - m1 + u * (2 * (a - b) + m0 + m1)))
    r = {}
    for k in cles[0][1]:
        if k in ('rd', 'rg', 'jd', 'jg'): r[k] = tuple(tuple(nz(val(lambda c, j=j: nz(c[k][j])))) for j in range(len(cles[0][1][k])))
        else: r[k] = float(val(lambda c: [c[k]])[0])
    return r
def corps(k):
    Q = np.zeros((66, 4)); bas = qm(rot('z', k['vr']), rot('x', k['p'])); Q[0] = qm(bas, N[0]); Q[1] = qm(bas, N[1]); T = bas
    for i in range(2, 9): T = qm(qm(qm(T, rot('z', k['tw'] / 7)), rot('y', k['lat'] / 7)), rot('x', k['dos'] / 7)); Q[i] = qm(T, N[i])
    cou = T
    for i in (9, 10, 11): cou = qm(qm(qm(cou, rot('z', -k['tw'] / 4)), rot('y', -k['lat'] / 4)), rot('x', k['cou'] / 3)); Q[i] = qm(cou, N[i])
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
arme = P(-8, 4, 6, ((.5, -.35, -.65), (.15, .8, .25)), ((-.55, -.1, -.75), (-.4, .6, -.55)), ((.1, .6, -.78), (.03, -.6, -.8)), ((-.1, -.15, -1), (-.05, -.75, -.65)), vr=-10, tw=-26)
tir = P(-6, 2, -4, ((.2, .75, .65), (.02, .7, .72)), ((-.5, -.5, -.7), (-.4, .2, -.88)), ((.1, .8, -.6), (.03, -.6, -.8)), ((-.1, -.25, -.95), (-.05, -.8, -.6)), vr=8, tw=28)
ouv = P(-10, -4, 0, ((.35, .1, -.9), (.05, .8, -.5)), ((-.3, -.3, -.9), (-.12, .3, -.95)), ((.14, .7, -.68), (.05, -.6, -.78)), ((-.12, -.15, -.98), (-.05, -.82, -.57)), tw=-14, lat=4)
ouv2 = P(-30, 16, 10, ((.62, -.15, .74), (.3, .3, .9)), ((-.82, -.38, .05), (-.62, .1, .74)), ((.12, .1, -1), (.04, -.88, -.45)), ((-.16, .6, -.76), (-.06, -.5, -.85)), 54, vr=-6, tw=-16, lat=6)
plane = P(-36, 10, 20, ((.7, .2, .66), (.22, .5, .84)), ((-.84, -.3, -.3), (-.62, .5, .25)), ((.2, .92, -.3), (.04, -.5, -.86)), ((-.14, -.28, -.95), (-.05, -.93, -.34)), 54, vr=-10, tw=22, lat=-8)
genou = P(-16, -16, 8, ((.72, .55, .12), (.12, .72, .68)), ((-.74, .4, -.3), (-.2, .92, .1)), ((.55, .8, .12), (-.15, -.42, -.9)), ((-.6, .66, -.2), (.1, -.6, -.8)), 50, vr=6, tw=-14, lat=5)
boule = P(0, -32, -30, ((.35, .75, -.55), (-.3, .8, -.5)), ((-.35, .75, -.55), (.3, .8, -.5)), ((.14, .9, .42), (.05, -.55, -.83)), ((-.14, .9, .42), (-.05, -.55, -.83)))
croix = P(0, 8, 8, ((.4, .2, -.88), (.1, .85, -.4)), ((-.35, -.25, -.88), (-.15, .3, -.94)), ((.1, .3, -.95), (.05, -.45, -.9)), ((-.12, .8, -.6), (-.05, -.5, -.85)), tw=18, lat=-5)
assis = P(6, -14, -6, ((.9, .1, .1), (.35, .45, .9)), ((-.9, .1, .0), (-.45, .4, .85)), ((.2, .9, .12), (.05, -.35, -.93)), ((-.2, .85, -.2), (-.08, -.55, -.83)))
etire = P(0, 14, 10, ((.4, .45, -.75), (-.45, .7, .5)), ((-.4, .45, -.75), (.45, .7, .35)), ((.06, .0, -1), (.04, -.3, -.95)), ((-.08, .2, -1), (-.04, -.55, -.85)), 55)
renv = P(0, 10, 14, ((.65, .3, -.5), (.2, .9, .2)), ((-.65, .3, -.5), (-.3, .9, .1)), ((.1, .15, -1), (.05, -.45, -.9)), ((-.14, .8, -.6), (-.05, -.55, -.83)), 50)
recul = P(14, -6, 10, ((.4, .3, .85), (.15, .5, .85)), ((-.35, .5, .78), (-.1, .7, .7)), ((.1, .9, .42), (.05, .9, -.42)), ((-.1, .86, .5), (-.05, .75, -.65)), 55, tw=-14)
arque = P(0, 8, 20, ((.42, .15, .88), (.1, .3, .95)), ((-.38, .35, .85), (-.08, .5, .86)), ((.1, .45, -.88), (.06, .3, -.95)), ((-.12, .7, -.7), (-.06, .15, -.98)), 58, tw=12)
zip1 = P(-6, 4, 14, ((.25, .1, .95), (-.05, .25, .97)), ((-.35, -.5, -.8), (-.25, .1, -.95)), ((.1, .6, -.8), (.04, -.7, -.7)), ((-.08, -.2, -1), (-.04, -.6, -.8)), 55)
zip2 = P(-9, 6, 16, ((.35, .1, .92), (-.1, .3, .95)), ((-.4, -.4, -.8), (-.3, .3, -.9)), ((.1, .35, -.93), (.04, -.8, -.6)), ((-.08, .05, -1), (-.04, -.75, -.65)), 55)
etoile = P(-64, 16, 38, ((.72, .1, .68), (.22, .45, .87)), ((-.86, -.2, .1), (-.5, .45, .72)), ((.3, .5, -.8), (.08, -.66, -.75)), ((-.24, -.1, -.96), (-.08, -.9, -.42)), 54, vr=7, tw=12, lat=-6)
etoile2 = P(-68, 18, 40, ((.8, 0, .5), (.34, .4, .85)), ((-.8, -.05, .4), (-.36, .45, .82)), ((.28, .3, -.9), (.08, -.8, -.6)), ((-.28, .15, -.94), (-.08, -.82, -.56)), 54)
def deux(k, d):                                       # toile tenue a deux mains : l'autre main rejoint la premiere
    r = dict(k); a = ((-.12 - d, .38, .92), (.3, .25, .93)); r['rg'] = (*a, charniere(a)); r['vr'] = k['vr'] * .3; r['tw'] = k['tw'] * .4; return r
def vrille(k, a, v): r = dict(k); r['p'] = k['p'] + a; r['vr'] = v; return r
def tourne(k, a): r = dict(k); r['p'] = k['p'] + a; return r
piq = P(-122, 8, 34, ((.42, .3, .86), (.02, .4, .92)), ((-.8, -.42, -.35), (-.6, -.05, -.75)), ((.1, .5, -.86), (.04, -.62, -.78)), ((-.1, -.15, -1), (-.04, -.4, -.92)), 55, vr=8, tw=16)
piq2 = P(-127, 10, 36, ((.5, .2, .84), (.08, .34, .94)), ((-.86, -.36, -.2), (-.66, .05, -.65)), ((.1, .34, -.93), (.04, -.74, -.66)), ((-.1, -.05, -1), (-.04, -.55, -.84)), 55, vr=12, tw=20)
approche = P(-6, -8, 10, ((.4, .35, -.84), (.1, .85, -.5)), ((-.45, .1, -.88), (-.25, .6, -.75)), ((.2, .45, -.87), (.1, -.1, -1)), ((-.2, .35, -.9), (-.1, -.2, -1)), 10, tw=8)
accroupi = P(-34, -18, 34, ((.4, .1, -.9), (.05, .5, -.86)), ((-.85, -.35, .2), (-.75, -.1, .6)), ((.35, .8, .1), (.05, -.45, -.89)), ((-.6, .75, -.1), (-.1, -.42, -.9)), 0, sol=1)
debout = P(-2, 0, 2, pied=0, sol=1)
mur = P(-10, 4, 16, ((.25, .3, .92), (.05, .45, .9)), ((-.5, .35, -.2), (-.2, .6, .75)), ((.3, .55, -.78), (.08, -.35, -.93)), ((-.35, .9, .1), (-.1, -.05, -1)), 0)
# le balancement suit la pente du vol : 0 = il tombe, .5 = tout en bas, 1 = il remonte
b0 = P(-34, 18, 12, ((.25, .3, .95), (-.1, .25, 1)), ((-.28, -.5, -.82), (-.15, -.1, -1)), ((.08, .12, -1), (-.06, -.93, -.35)), ((-.08, -.2, -1), (.05, -.9, -.45)), 58, vr=-14, tw=24, lat=-8)
b1 = P(-24, 16, 12, ((.4, .35, .85), (-.25, .2, .95)), ((-.28, -.38, -.88), (-.12, .15, -.98)), ((.08, -.1, -1), (-.05, -.85, -.55)), ((-.08, -.3, -.95), (.05, -.8, -.6)), 58, vr=-9, tw=16, lat=-10)
b2 = P(-7, 6, 6, ((.45, .4, .8), (-.28, .15, .95)), ((-.27, .05, -.96), (-.05, .65, -.76)), ((.12, .55, -.82), (0, -.65, -.76)), ((-.1, .1, -1), (0, -.8, -.6)), 52, tw=0, lat=-7)
b3 = P(16, -12, -4, ((.4, .4, .82), (-.25, .2, .95)), ((-.27, .35, -.9), (.05, .85, -.5)), ((.13, 1, .1), (.04, -.35, -.93)), ((-.13, .75, -.62), (-.04, -.6, -.8)), 52, vr=8, tw=-16, lat=5)
b4 = P(34, -14, -8, ((.25, .4, .9), (-.12, .3, .95)), ((-.3, .6, -.74), (.05, .95, -.2)), ((.12, .9, .5), (.05, .25, -.97)), ((-.12, .9, -.05), (-.05, -.3, -.95)), 58, vr=12, tw=-26, lat=9)
c1 = P(-14, 4, 12, ((.35, -.7, -.6), (.15, -.1, -1)), ((-.3, .65, -.6), (-.05, .85, .45)), ((.08, .8, -.6), (.04, -.05, -1)), ((-.08, -.55, -.83), (-.05, -.95, -.3)), 10, vr=8)
c2 = P(-16, 5, 13, ((.38, -.2, -.9), (.15, .5, -.85)), ((-.38, .1, -.9), (-.1, .8, -.3)), ((.08, .1, -1), (.04, -.25, -.97)), ((-.08, .45, -.88), (-.05, -.93, -.35)), 5)
mur2 = P(-10, 4, 16, ((.45, .3, .5), (.1, .6, .75)), ((-.45, .3, .5), (-.1, .6, .75)), ((.4, .75, -.4), (.1, -.3, -.95)), ((-.4, .75, -.4), (-.1, -.3, -.95)), 0)
# numero : (nom, boucle, [(temps, pose)...])   les numeros sont ceux du plugin toile.lua
POSES = [('TIR', 0, [(0, mel(arme, tir, .6)), (.13, tir), (.4, mel(tir, b0, .55))]),
         ('BALANCE', 2, [(0, b0), (.4, b1), (.8, b2), (1.2, b3), (1.6, b4)]),
         ('COURSE', 3, [(0, c1), (.25, c2), (.5, miroir(c1)), (.75, miroir(c2)), (1., c1)]),
         ('SALTO', 0, [(0, tourne(ouv, 0)), (.2, tourne(boule, 60)), (.5, tourne(boule, 235)), (.72, tourne(croix, 340)), (.87, tourne(mel(croix, plane, .6), 360))]),
         ('CHUTE', 1, [(0, plane), (.7, genou), (1.45, ouv2), (2.4, miroir(plane)), (3.1, miroir(genou)), (3.85, miroir(ouv2)), (4.8, plane)]),
         ('PIQUE', 1, [(0, piq), (.4, piq2), (.8, piq)]),
         ('RECEPTION', 0, [(0, approche), (.2, approche), (.4, accroupi), (.55, accroupi), (.87, debout)]),
         ('MUR', 3, [(0, mur), (.25, mur2), (.5, miroir(mur)), (.75, miroir(mur2)), (1., mur)]),
         ('TIR_G', 0, None), ('BALANCE_G', 2, None),
         ('VRILLE', 0, [(0, ouv), (.25, vrille(etire, 55, 10)), (.65, vrille(etire, 150, 90)), (1.0, vrille(renv, 225, 190)), (1.35, vrille(assis, 315, 310)), (1.6, vrille(mel(assis, plane, .7), 360, 360))]),
         ('SALTO_ARR', 0, [(0, tourne(b4, 0)), (.2, tourne(recul, 45)), (.5, tourne(arque, 150)), (.82, tourne(boule, 270)), (1.05, tourne(plane, 350)), (1.13, tourne(plane, 360))]),
         ('ZIP', 1, [(0, zip1), (.5, zip2), (1., zip1)]),
         ('ETOILE', 1, [(0, etoile), (.4, etoile2), (.8, miroir(etoile)), (1.2, miroir(etoile2)), (1.6, etoile)]), ('ZIP_G', 1, None),
         ('BALANCE_2', 2, [(0, deux(b0, .1)), (.4, deux(b1, .15)), (.8, deux(b2, .2)), (1.2, deux(b3, .15)), (1.6, deux(b4, .1))]), ('BALANCE_2G', 2, None),
         ('TIR_2', 0, [(0, mel(deux(arme, .1), deux(tir, .1), .6)), (.13, deux(tir, .1)), (.4, mel(deux(tir, .1), deux(b0, .1), .55))]), ('TIR_2G', 0, None)]
for i, s in ((8, 0), (9, 1), (14, 12), (16, 15), (18, 17)): POSES[i] = (POSES[i][0], POSES[i][1], [(t, miroir(k)) for t, k in POSES[s][2]])
im, seg = [], []
for nom, boucle, cles in POSES:
    nf = int(round(cles[-1][0] * FPS)) + (0 if boucle & 1 else 1); seg.append((len(im), nf, boucle, nom))
    for f in range(nf):
        t, fin = min(f / FPS, cles[-1][0]), cles[-1][0]; k = courbe(cles, boucle, t)
        if boucle in (1, 2):          # le torse mene, bras puis cuisses puis tibias suivent
            def tard(r): return courbe(cles, boucle, (t - r) % fin if boucle == 1 else max(0., t - r))
            e = tard(.04); k['rd'], k['rg'] = e['rd'], e['rg']
            c, g = tard(.05), tard(.11)
            for j in ('jd', 'jg'): k[j] = (c[j][0], g[j][1])
        im.append(corps(k))
F = len(im)
q = np.stack([x[0] for x in im]); assert np.isfinite(q).all()
clip = struct.pack('<fHHHHHH9f', FPS, F, 0, 66, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1) + ent + np.round(q * 32767).astype('<i2').tobytes()
clip += b'\0' * (-len(clip) % 4) + np.stack([x[1] for x in im]).astype('<f4').tobytes(); assert len(clip) <= 0x31200
blobs = [b[offs[i]:offs[i + 1]] for i in range(118)] + [clip + b'\0' * (-len(clip) % 16)]
pos = 8 + 4 * 119; o2 = []; pad = -pos % 16; pos += pad
for x in blobs: o2.append(pos); pos += len(x) + (-len(x) % 16)
open(OUT, 'wb').write(struct.pack('<4sI119I', b'KEMO', 119, *o2) + b'\0' * pad + b''.join(x + b'\0' * (-len(x) % 16) for x in blobs))
open(SEG, 'w', newline='\n').write('/* genere par tools/toile_poses.py - ne pas editer */\n#define TL_CLIP 118   /* clip 119 de emotes.bin : nos poses de balancement */\n#define TL_N %d\n#define TL_FRAMES %d\nstatic const struct { uint16_t start; uint8_t n, loop; } TL_SEG[TL_N] = {\n%s};\n' % (len(seg), F, ''.join('    { %d, %d, %d },   /* %d %s */\n' % (s, m, l, i + 1, nm) for i, (s, m, l, nm) in enumerate(seg))))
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
