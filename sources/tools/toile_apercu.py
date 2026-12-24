# apercu anime des poses, lu dans le vrai clip : python toile_apercu.py emotes_toile.bin sortie.gif
import struct,sys,re,os,numpy as np
from PIL import Image,ImageDraw,ImageFont
b=open(sys.argv[1],'rb').read();o=struct.unpack_from('<119I',b,8)[118];F=struct.unpack_from('<H',b,o+4)[0]
par=[struct.unpack_from('<h',b,o+52+28*i+8)[0] for i in range(66)]
q=np.frombuffer(b,'<i2',F*264,o+52+28*66).reshape(F,66,4)/32767.
off=np.frombuffer(b,'<f4',F*3,(o+52+28*66+F*528+3)&~3).reshape(F,3)
seg=[tuple(map(int,m)) for m in re.findall(r'\{ (\d+), (\d+), (\d) \}',open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'../rt/krm_toile_seg.h')).read())]
NOM=['Tir droit','Balance droite','Jambes devant','Salto','Chute','Pique','Reception','Mur','Tir gauche','Balance gauche','Vrille','Salto arriere','Traction','Chute libre']
LO={1:.08,12:.15,39:.15,13:.28,40:.28,14:.25,41:.25,15:.1,42:.1,35:.45,62:.45,36:.42,63:.42,37:.15,64:.15,38:.07,65:.07,9:.06,10:.06,11:.2,**{i:.06 for i in range(2,9)}}
def rx(Q,v=(1,0,0)):
    u=Q[:3];return np.array(v)+2*np.cross(u,np.cross(u,v)+Q[3]*np.array(v))
def bones(k):
    fin={};R=[];X=rx(q[k][0]);Rg=np.cross
    # hanches : perpendiculaire a la charniere des cuisses, mesuree sur le bassin
    for i in [1]+list(range(2,13))+[39,13,14,15,40,41,42,35,36,37,38,62,63,64,65]:
        if i==1:a=np.zeros(3)
        elif i in(35,62):a=(-1 if i==35 else 1)*.1*DR(k)
        else:a=fin[par[i]]
        e=a+LO[i]*rx(q[k][i]);fin[i]=e;R.append((i,a+off[k],e+off[k]))
    return R
def DR(k):                       # droite du bassin = axe Z des cuisses (charniere commune)
    z=rx(q[k][62],(0,0,1));return z/np.linalg.norm(z)
S=2;W,H,K=230*S,270*S,88*S;ft=ImageFont.truetype('C:/Windows/Fonts/segoeuib.ttf',17*S)
c,s=np.cos(np.radians(38)),np.sin(np.radians(38))
def P(v,cx,cy):return(cx+(v[1]*c+v[0]*s)*K,cy-(v[2]*.98-(v[1]*s-v[0]*c)*.12)*K)
T=[];N=50
for f in range(N):
    im=Image.new('RGB',(W*5,H*3),(22,24,31));d=ImageDraw.Draw(im)
    for n,(st,m,l) in enumerate(seg):
        t=f if l else f%25                          # poses non bouclees : jouees deux fois
        k=st+(t%m if l else min(t,m-1));x0,y0=(n%5)*W,(n//5)*H;cx,cy=x0+W//2,y0+H*(.56 if n!=5 else .5)
        d.text((x0+W/2,y0+8*S),NOM[n],font=ft,fill=(235,235,240),anchor='mt')
        if n==6:d.line((x0+30*S,cy+.95*K,x0+W-30*S,cy+.95*K),fill=(90,95,110),width=2*S)
        for i,a,e in sorted(bones(k),key=lambda r:-(r[1][0]+r[2][0])*-1):
            col=(235,60,75) if i in(39,40,41,42,62,63,64,65) else (70,130,255) if i in(12,13,14,15,35,36,37,38) else (225,225,230)
            p,r=P(a,cx,cy),P(e,cx,cy);w=(15 if i==11 else 10 if 1<=i<=10 else 7)*S//1
            d.line((*p,*r),fill=col,width=w)
            for z in(p,r):d.ellipse((z[0]-w/2,z[1]-w/2,z[0]+w/2,z[1]+w/2),fill=col)
    T.append(im.quantize(48))
T[0].save(sys.argv[2],save_all=True,append_images=T[1:],duration=67,loop=0,optimize=True)
T[8].convert('RGB').resize((W*5//2,H*3//2)).save(sys.argv[2]+'.png');print(os.path.getsize(sys.argv[2]))
