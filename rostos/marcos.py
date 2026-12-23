import numpy as np,sys
S=sys.argv[1]
for a in("homem","mulher","anim","escultura"):
    b=open(f"{S}/base/{a}.tri","rb").read(); nv,nt=np.frombuffer(b,np.int32,2); ex,er=np.frombuffer(b,np.float32,2,8); v=np.frombuffer(b,np.float32,nv*3,16).reshape(-1,3); t=np.frombuffer(b,np.int32,nt*3,16+nv*12).reshape(-1,3)
    # mapa de profundidade frontal, passo .5 mm
    st=.0005; X=np.arange(0,.09,st); Y=np.arange(-.125,.06,st); Z=np.full((len(Y),len(X)),-1.); T=v[t]; T=T[(T[:,:,2].max(1)>-.02)&(T[:,:,0].max(1)>-.002)]
    for q in T:
        x0,x1=q[:,0].min(),q[:,0].max();y0,y1=q[:,1].min(),q[:,1].max()
        i0,i1=max(0,int(np.ceil(x0/st))),min(len(X)-1,int(np.floor(x1/st)));j0,j1=max(0,int(np.ceil((y0+.125)/st))),min(len(Y)-1,int(np.floor((y1+.125)/st)))
        if i1<i0 or j1<j0: continue
        gx,gy=np.meshgrid(X[i0:i1+1],Y[j0:j1+1]); d=(q[1,0]-q[0,0])*(q[2,1]-q[0,1])-(q[2,0]-q[0,0])*(q[1,1]-q[0,1])
        if abs(d)<1e-14: continue
        w1=((gx-q[0,0])*(q[2,1]-q[0,1])-(q[2,0]-q[0,0])*(gy-q[0,1]))/d; w2=((q[1,0]-q[0,0])*(gy-q[0,1])-(gx-q[0,0])*(q[1,1]-q[0,1]))/d; ok=(w1>=-1e-4)&(w2>=-1e-4)&(w1+w2<=1.0001); z=q[0,2]+w1*(q[1,2]-q[0,2])+w2*(q[2,2]-q[0,2]); s=Z[j0:j1+1,i0:i1+1]; s[ok]=np.maximum(s[ok],z[ok])
    np.save(f"{S}/base/{a}_z.npy",Z)
    c=Z[:,1]; g=lambda y:int(round((y+.125)/st)); nt_=np.argmax(c); print(a,"ponta nariz y %.4f z %.4f"%(Y[nt_],c[nt_]))
    seg=slice(g(-.085),g(-.055)); 
    print(" perfil:",[(round(float(Y[j]),4),round(float(c[j]),4)) for j in range(g(-.118),g(.05),5)])
    # linha da boca: sulco mais fundo por x
    ml=[]
    for i in range(0,64,6):
        col=Z[g(-.080):g(-.060),i]; k=1+np.argmax(-(2*col[1:-1]-col[:-2]-col[2:])); ml.append((round(X[i],3),round(float(Y[g(-.080)+k]),4),round(float(-(2*col[k]-col[k-1]-col[k+1])),5)))
    print(" boca:",ml)
    # palpebras: onde o globo aparece
    l=[]
    for x in np.arange(ex-.018,ex+.0181,.002):
        i=int(round(x/st)); vis=[]
        for j in range(g(-.012),g(.012)):
            r2=er*er-(X[i]-ex)**2-Y[j]**2
            if r2>0 and np.sqrt(r2)>Z[j,i]: vis.append(Y[j])
        l.append((round(float(x-ex),4),round(float(min(vis)),4) if vis else None,round(float(max(vis)),4) if vis else None))
    print(" olho:",l)
