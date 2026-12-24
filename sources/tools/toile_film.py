# film du vol simule (test/t_vol.c, FILM=1) avec les vraies poses : python toile_film.py emotes_toile.bin film.txt sortie.gif
import sys; SORTIE=sys.argv[3]; TXT=sys.argv[2]; sys.argv=[sys.argv[0],sys.argv[1],'']
import os,numpy as np
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'toile_apercu.py'),encoding='utf-8').read().split('S=2;W')[0]; exec(src.replace('__file__','sys.argv[0]'))
from PIL import Image,ImageDraw,ImageFont
D=np.loadtxt(TXT); v=D[D[:,4]==11][0,0]; D=D[(D[:,0]>v-5)&(D[:,0]<v+4)]; W,H=960,540; T=[]; ft=ImageFont.truetype('C:/Windows/Fonts/segoeuib.ttf',26)
def R(Q,v): u=Q[:3]; return v+2*np.cross(u,np.cross(u,v)+Q[3]*v)
cur=0;t0=0;last=None;frm=None;tf=0;cz=D[0,3]
for k,r in enumerate(D):
    t,p,n,Q,st,an=r[0],r[1:4],int(r[4]),r[5:9],int(r[9]),r[10:13]
    if n!=cur: frm=last; tf=t; t0=t; cur=n
    if n: s,m,l=seg[n-1]; f=(t-t0)*15; f=f%m if l else min(f,m-1); B={i:(a,e) for i,a,e in bones(s+int(f))}
    else: s=seg[6][0]+13; B={i:(a,e) for i,a,e in bones(s)}
    if frm is not None and t-tf<.16: w=(t-tf)/.16; B={i:(frm[i][0]*(1-w)+B[i][0]*w,frm[i][1]*(1-w)+B[i][1]*w) for i in B}
    last=B; cz+=(p[2]-cz)*.3; K=62
    pr=lambda v:(W*.42+(v[1]-p[1])*K*.985+(v[0]-p[0])*K*.17,H*.56-(v[2]-cz)*K)
    im=Image.new('RGB',(W,H),(120,165,205)); d=ImageDraw.Draw(im); sol=pr(np.array([p[0],p[1],0]))[1]
    for by in range(int(p[1]//14)*14-14,int(p[1])+28,14):
        h=18+(by*7919)%23; x0,y0=pr(np.array([p[0],by,h])); x1=x0+9*K; d.rectangle((x0,y0,x1,max(sol,y0)),fill=(92,108,122))
        for wz in range(1,int(h),3):
            yy=pr(np.array([0,0,wz+1.6]))[1]; d.rectangle((x0+20,yy,x1-20,yy+60),fill=(70,86,102))
    if sol<H: d.rectangle((0,sol,W,H),fill=(70,72,78))
    P={i:(p+R(Q,a) if n else p+a,p+R(Q,e) if n else p+e) for i,(a,e) in B.items()}
    if st==1: main=P[42 if n in (1,2) else 15][1]; d.line((*pr(main),*pr(an)),fill=(250,250,255),width=3)
    for i in sorted(P,key=lambda i:0 if i in(12,13,14,15,35,36,37,38) else 1 if i<12 else 2):
        a,e=map(pr,P[i]); col=(200,30,45) if i in(39,40,41,42) or i<12 else (35,70,190); w=17 if i==11 else 15 if i<=10 else 9
        d.line((*a,*e),fill=col,width=w)
        for z in(a,e): d.ellipse((z[0]-w/2,z[1]-w/2,z[0]+w/2,z[1]+w/2),fill=col)
    d.text((16,12),NOM[n-1] if n else 'Au sol',font=ft,fill='white')
    T.append(im.quantize(40))
T[0].save(SORTIE,save_all=True,append_images=T[1:],duration=50,loop=0,optimize=True); print(len(T),os.path.getsize(SORTIE))
s=Image.new('RGB',(W*2,H*3))
for j,k in enumerate(np.r_[np.linspace(8,96,4),np.linspace(100,132,8)].astype(int)): s.paste(T[k].convert('RGB').resize((W//2,H//2)),((j%4)*W//2,(j//4)*H//2))
s.crop((0,0,W*2,H*3//2)).save(TXT+'.png')
