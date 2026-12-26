# mesure de fluidite : python toile_robot.py a.bin b.bin (poses image par image du simulateur, POSE=)
import sys,numpy as np
G={'bras':(13,40),'avant-bras':(14,41),'cuisses':(35,62),'mollets':(36,63)}
for p in sys.argv[1:]:
    b=np.fromfile(p,'<f4').reshape(-1,5+264);t=b[:,0];q=b[:,5:].reshape(-1,66,4);ok=np.diff(t)<.02
    print(p[-6:],len(t),'images')
    om=[]
    for k in range(66):                                      # vitesse de rotation relative au bassin
        c=q[:,0]*[-1,-1,-1,1];a=c;d=q[:,k]
        r=np.stack([a[:,3]*d[:,0]+a[:,0]*d[:,3]+a[:,1]*d[:,2]-a[:,2]*d[:,1],a[:,3]*d[:,1]-a[:,0]*d[:,2]+a[:,1]*d[:,3]+a[:,2]*d[:,0],a[:,3]*d[:,2]+a[:,0]*d[:,1]-a[:,1]*d[:,0]+a[:,2]*d[:,3],a[:,3]*d[:,3]-a[:,0]*d[:,0]-a[:,1]*d[:,1]-a[:,2]*d[:,2]],1)
        x,y=r[:-1]*[-1,-1,-1,1],r[1:]
        w=np.stack([x[:,3]*y[:,0]+x[:,0]*y[:,3]+x[:,1]*y[:,2]-x[:,2]*y[:,1],x[:,3]*y[:,1]-x[:,0]*y[:,2]+x[:,1]*y[:,3]+x[:,2]*y[:,0],x[:,3]*y[:,2]+x[:,0]*y[:,1]-x[:,1]*y[:,0]+x[:,2]*y[:,3]],1)*np.sign((r[:-1]*r[1:]).sum(1))[:,None]
        om.append(np.degrees(2*np.arcsin(np.clip(w,-1,1)))*60)
    for n,(i,j) in G.items():
        v=np.concatenate([np.linalg.norm(om[k][ok],axis=1) for k in(i,j)]);a=np.concatenate([np.linalg.norm(np.diff(om[k],axis=0)[ok[1:]&ok[:-1]],axis=1)*60 for k in(i,j)])
        print('  %-11s fige (<6 deg/s) %4.1f %%  vitesse med %4.0f  a-coup p99 %6.0f max %6.0f deg/s2'%(n,100*(v<6).mean(),np.median(v),np.percentile(a,99),a.max()))
    c=[np.corrcoef(np.linalg.norm(om[i][ok],axis=1),np.linalg.norm(om[j][ok],axis=1))[0,1] for i,j in((13,35),(40,62),(13,40),(35,62))];print('  membres qui bougent ensemble : %.2f'%np.mean(c))
