# film du vol simule : os et traits sortis du VRAI code (test/t_vol.c, FILM=1) : python toile_film9.py film.txt sortie.gif t0 t1 [planche seule]
import sys,os,numpy as np
from PIL import Image,ImageDraw,ImageFont
TXT,OUT,T0,T1=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]); SEUL=len(sys.argv)>5
A=np.array;W,H,F_=960,540,620;ft=ImageFont.truetype('C:/Windows/Fonts/segoeuib.ttf',24);MUR8='n8' in TXT
NOM=['Tir','Balance','Course sur mur','Salto','Chute','Pique','Reception','Escalade','Tir gauche','Balance gauche','Vrille','Salto arriere','Traction','Chute libre','Traction gauche','Balance deux mains','Balance deux mains G','Tir deux mains','Tir deux mains G']
LO={1:.08,12:.15,39:.15,13:.28,40:.28,14:.25,41:.25,15:.1,42:.1,35:.45,62:.45,36:.42,63:.42,37:.15,64:.15,38:.07,65:.07,9:.06,10:.06,11:.2,**{i:.06 for i in range(2,9)}}
PAR={**{i:i-1 for i in range(2,12)},12:8,39:8,13:12,14:13,15:14,40:39,41:40,42:41,36:35,37:36,38:37,63:62,64:63,65:64}
def rx(Q,v): u=Q[:3];v=A(v,float);return v+2*np.cross(u,np.cross(u,v)+Q[3]*v)
def os_(q,off):
    z=rx(q[62],(0,0,1));fin={};R=[]
    for i in [1]+list(range(2,13))+[39,13,14,15,40,41,42,35,36,37,38,62,63,64,65]:
        a=A([0,0,0.]) if i==1 else z*(.1 if i==62 else -.1) if i in(35,62) else fin[PAR[i]]
        e=a+LO[i]*rx(q[i],(1,0,0));fin[i]=e;R.append((i,a+off,e+off))
    return R
def haut(b): return 25+(b*7919)%71
L=[A(l.split(),float) for l in open(TXT) if l.count(' ')>270];L=[l for l in L if T0<l[0]<T1]
if SEUL: L=[L[k] for k in np.linspace(0,len(L)-1,16).astype(int)]
FR=[]
for n_,r in enumerate(L):
    p,n,c=r[1:4],int(r[4]),r[5:8];q=r[8:272].reshape(66,4);off=r[272:275];S=r[275:].reshape(-1,7)
    f=p+A([0,0,1.4])-c if c[2]>.61 else p+A([0,0,1.4])-c; f/=np.linalg.norm(f);rt=np.cross(f,[0,0,1.]);rt/=np.linalg.norm(rt);up=np.cross(rt,f)
    vw=lambda v:A([(v-c)@rt,(v-c)@up,(v-c)@f])
    im=Image.new('RGB',(W,H),(135,180,220));d=ImageDraw.Draw(im,'RGBA')
    def poly(pts,col):
        qq=[vw(A(x,float)) for x in pts];o=[]
        for i in range(len(qq)):
            u,v=qq[i],qq[(i+1)%len(qq)]
            if u[2]>.3:o.append(u)
            if (u[2]>.3)!=(v[2]>.3):k=(.3-u[2])/(v[2]-u[2]);o.append(u+(v-u)*k)
        if len(o)>2:d.polygon([(np.clip(W/2+x*F_/z,-4000,5000),np.clip(H/2-y*F_/z,-4000,5000)) for x,y,z in o],fill=col)
    poly([(-400,p[1]-60,0),(400,p[1]-60,0),(400,p[1]+900,0),(-400,p[1]+900,0)],(96,98,104))
    if MUR8:
        poly([(-60,24,0),(60,24,0),(60,24,200),(-60,24,200)],(128,112,102))
        for z in np.arange(3,110,4.5):
            for x in range(-40,40,5): poly([(x,24,z),(x+3,24,z),(x+3,24,z+2.3),(x,24,z+2.3)],(58,74,96))
    else:
        poly([(-12,p[1]-60,.01),(12,p[1]-60,.01),(12,p[1]+900,.01),(-12,p[1]+900,.01)],(62,64,70))
        for by in range(int(p[1]//34)+11,int(p[1]//34)-3,-1):
            fog=min(1,max(0,(by*34-p[1])/380));mix=lambda q:tuple(int(x*(1-fog)+y*fog) for x,y in zip(q,(135,180,220)))
            for s in(-1,1):
                h=haut(by+(40 if s>0 else 0));y0,y1=by*34,by*34+28;g=((by*37+s*11)%5)*9;m=mix((118+g,104+g,96+g));m2=mix((92+g,80+g,74+g));w=mix((58,74,96));x=s*12
                if c[2]>h:poly([(x,y0,h),(s*60,y0,h),(s*60,y1,h),(x,y1,h)],mix((80,82,86)))
                if c[1]<y0:poly([(x,y0,0),(s*60,y0,0),(s*60,y0,h),(x,y0,h)],m2)
                if abs(c[0])<12:
                    poly([(x,y0,0),(x,y1,0),(x,y1,h),(x,y0,h)],m)
                    if fog<.75:
                        for z in np.arange(3,h-2,4.5):
                            for yy in range(y0+2,y1-2,5):poly([(x,yy,z),(x,yy+3,z),(x,yy+3,z+2.3),(x,yy,z+2.3)],w)
    def traits():
        for x,y,w,h,an,rgb,al in S:
            rgb=int(rgb);X,Y=x*W,y*H;l=w*W;e=h*H*2/2*1.0;cx,sy=np.cos(an)*l/2,-np.sin(an)*l*0;dx=np.cos(an);dy=-np.sin(an)
            # largeur en unites d'ecran : angle calcule dans l'espace 0..1 comme le menu
            ax,ay=dx*w/2*W,dy*w/2*H;d.line((X-ax,Y-ay,X+ax,Y+ay),fill=(rgb>>16&255,rgb>>8&255,rgb&255,int(al)),width=max(1,int(round(h*H*1.6))))
    if n:
        B=[(i,p+a,p+e) for i,a,e in os_(q,off)]
        for i,a,e in sorted(B,key=lambda b:-vw(b[1])[2]):
            u,v=vw(a),vw(e)
            if u[2]<.3 or v[2]<.3:continue
            q0,q1=[(W/2+k[0]*F_/k[2],H/2-k[1]*F_/k[2]) for k in(u,v)];col=(240,150,40) if i in(39,40,41,42,12,13,14,15) or i<12 else (45,50,60);w=(.26 if i==11 else .24 if i<=10 else .13)*F_/u[2]
            d.line((*q0,*q1),fill=col,width=int(w))
            for z in(q0,q1):d.ellipse((z[0]-w/2,z[1]-w/2,z[0]+w/2,z[1]+w/2),fill=col)
    traits();d.text((16,10),'%s   %.1f s'%(NOM[n-1] if n else 'Au sol',r[0]),font=ft,fill='white',stroke_width=2,stroke_fill=(20,20,30))
    FR.append(im)
if not SEUL:
    G=[x.resize((720,405),Image.LANCZOS).quantize(64) for x in FR];G[0].save(OUT,save_all=True,append_images=G[1:],duration=50,loop=0,optimize=True);print(len(G),os.path.getsize(OUT))
s=Image.new('RGB',(1920,1080));
for j,k in enumerate(np.linspace(0,len(FR)-1,16).astype(int)):s.paste(FR[k].resize((480,270),Image.LANCZOS),((j%4)*480,(j//4)*270))
s.save(OUT+'.png')
