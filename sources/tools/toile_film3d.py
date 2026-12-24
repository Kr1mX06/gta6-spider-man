# film 3D du vol simule (test/t_vol.c, cas 4, FILM=1), camera derriere le perso : python toile_film3d.py emotes_toile.bin film.txt sortie.gif t0 t1 pente
import sys; BIN,TXT,SORTIE=sys.argv[1:4]; T0,T1,PENTE=map(float,sys.argv[4:7]); sys.argv=[sys.argv[0],BIN,'']
import os,numpy as np
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'toile_apercu.py'),encoding='utf-8').read().split('S=2;W')[0].replace('__file__','sys.argv[0]'))
from PIL import Image,ImageDraw,ImageFont
D=np.loadtxt(TXT); D=D[(D[:,0]>T0)&(D[:,0]<T1)]; W,H=960,540; F_=620; ft=ImageFont.truetype('C:/Windows/Fonts/segoeuib.ttf',26); A=np.array
def R(Q,v): u=Q[:3]; return v+2*np.cross(u,np.cross(u,v)+Q[3]*v)
def haut(b): return 25+(b*7919)%71
def film():
    T=[];cur=0;t0=0;last=frm=None;tf=0;cd=None
    for r in D:
        t,p,n,Q,st,an,hv,hs=r[0],r[1:4],int(r[4]),r[5:9],int(r[9]),r[10:13],int(r[13]),r[14:17]
        a=.45*np.sin(t*.7); dr=A([np.sin(a),np.cos(a),PENTE]); dr/=np.linalg.norm(dr)
        d2=A([np.sin(a),np.cos(a),min(PENTE,.32)]); d2/=np.linalg.norm(d2); c=p-d2*6.5+A([0,0,1.4]); c[2]=max(c[2],.6)
        f=d2; rt=np.cross(f,[0,0,1.]); rt/=np.linalg.norm(rt); up=np.cross(rt,f)
        vw=lambda v:A([(v-c)@rt,(v-c)@up,(v-c)@f])
        def poly(d,pts,col):
            q=[vw(A(x,float)) for x in pts]; o=[]
            for i in range(len(q)):
                u,v=q[i],q[(i+1)%len(q)]
                if u[2]>.3:o.append(u)
                if (u[2]>.3)!=(v[2]>.3): k=(.3-u[2])/(v[2]-u[2]); o.append(u+(v-u)*k)
            if len(o)>2: d.polygon([(np.clip(W/2+x*F_/z,-4000,5000),np.clip(H/2-y*F_/z,-4000,5000)) for x,y,z in o],fill=col)
        def pr(v): x,y,z=vw(v); return None if z<.3 else (W/2+x*F_/z,H/2-y*F_/z,z)
        im=Image.new('RGB',(W,H),(135,180,220)); d=ImageDraw.Draw(im)
        poly(d,[(-400,p[1]-60,0),(400,p[1]-60,0),(400,p[1]+900,0),(-400,p[1]+900,0)],(96,98,104)); poly(d,[(-12,p[1]-60,.01),(12,p[1]-60,.01),(12,p[1]+900,.01),(-12,p[1]+900,.01)],(62,64,70))
        for by in range(int(p[1]//34)+11,int(p[1]//34)-3,-1):
            fog=min(1,max(0,(by*34-p[1])/380)); mix=lambda q:tuple(int(x*(1-fog)+y*fog) for x,y in zip(q,(135,180,220)))
            for s in(-1,1):
                h=haut(by+(40 if s>0 else 0)); y0,y1=by*34,by*34+28; g=((by*37+s*11)%5)*9; m=mix((118+g,104+g,96+g)); m2=mix((92+g,80+g,74+g)); w=mix((58,74,96)); x=s*12
                if c[2]>h: poly(d,[(x,y0,h),(s*60,y0,h),(s*60,y1,h),(x,y1,h)],mix((80,82,86)))
                if c[1]<y0: poly(d,[(x,y0,0),(s*60,y0,0),(s*60,y0,h),(x,y0,h)],m2)
                if abs(c[0])<12: 
                    poly(d,[(x,y0,0),(x,y1,0),(x,y1,h),(x,y0,h)],m)
                    if fog<.75:
                        for z in np.arange(3,h-2,4.5):
                            for yy in range(y0+2,y1-2,5): poly(d,[(x,yy,z),(x,yy+3,z),(x,yy+3,z+2.3),(x,yy,z+2.3)],w)
        if n!=cur: frm=last;tf=t;t0=t;cur=n
        if n: s_,m_,l_=seg[n-1];k=(t-t0)*15;k=k%m_ if l_ else min(k,m_-1);B={i:(u,e) for i,u,e in bones(s_+int(k))}
        else: B={i:(u,e) for i,u,e in bones(seg[6][0]+13)}
        if frm is not None and t-tf<.16: w_=(t-tf)/.16;B={i:(frm[i][0]*(1-w_)+B[i][0]*w_,frm[i][1]*(1-w_)+B[i][1]*w_) for i in B}
        last=B;P={i:(p+R(Q,u) if n else p+u,p+R(Q,e) if n else p+e) for i,(u,e) in B.items()}
        if hv and st!=1:
            q=pr(hs)
            if q:
                x,y,z=q;rr=max(9,15-z*.05)
                for w2,col in((6,(20,20,26)),(3,(255,255,255))): d.ellipse((x-rr-w2/2,y-rr-w2/2,x+rr+w2/2,y+rr+w2/2),outline=col,width=w2)
                for i in range(3): u=i*np.pi/3;d.line((x-rr*np.cos(u),y-rr*np.sin(u),x+rr*np.cos(u),y+rr*np.sin(u)),fill=(226,38,58),width=2)
        if st==1:
            i=42 if n in(1,2,3,13) else 15;q0=pr(P[i][1]);v=an
            for k in np.linspace(1,0,30):
                q1=pr(P[i][1]*(1-k)+an*k)
                if q1:break
            if q0 and q1:d.line((*q0[:2],*q1[:2]),fill=(250,250,255),width=3)
        for i in sorted(P,key=lambda i:-vw(P[i][0])[2]):
            q0,q1=pr(P[i][0]),pr(P[i][1])
            if not q0 or not q1:continue
            col=(205,30,45) if i in(39,40,41,42,12,13,14,15) or i<12 else (35,70,190);w=(.26 if i==11 else .24 if i<=10 else .13)*F_/q0[2]
            d.line((*q0[:2],*q1[:2]),fill=col,width=int(w))
            for z in(q0,q1):d.ellipse((z[0]-w/2,z[1]-w/2,z[0]+w/2,z[1]+w/2),fill=col)
        if n:
            q=pr(c+dr*50)
            for i in range(12):u=i*np.pi/6;x,y=W/2+20*np.cos(u),(q[1] if q else H/2)+20*np.sin(u);d.rectangle((x-1,y-1,x+1,y+1),fill='white')
        d.text((16,12),NOM[n-1] if n else 'Au sol',font=ft,fill='white',stroke_width=2,stroke_fill=(20,20,30)); T.append(im.resize((720,405),Image.LANCZOS).quantize(64))
    T[0].save(SORTIE,save_all=True,append_images=T[1:],duration=50,loop=0,optimize=True);print(len(T),os.path.getsize(SORTIE))
    s=Image.new('RGB',(1920,1080))
    for j,k in enumerate(np.linspace(4,len(T)-1,16).astype(int)):s.paste(T[k].convert('RGB').resize((480,270)),((j%4)*480,(j//4)*270))
    s.save(TXT+'.png')
film()
