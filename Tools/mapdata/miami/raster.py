import sys; sys.path.insert(0,'scripts')
from prof import stv
import numpy as np
from PIL import Image
f,out,s0,s1,t0,t1,px=sys.argv[1],sys.argv[2],*map(float,sys.argv[3:8])
d=np.load(f); s,t=stv(d['x'],d['y']); m=(s>s0)&(s<s1)&(t>t0)&(t<t1)
s,t,z,c,I=s[m],t[m],d['z'][m],d['cls'][m],d['inten'][m].astype(float)
W=int((t1-t0)/px); H=int((s1-s0)/px); ix=np.clip(((t-t0)/px).astype(int),0,W-1); iy=np.clip(((s1-s)/px).astype(int),0,H-1); k=iy*W+ix
def agg(v,mask,how):
    r=np.full(W*H,np.nan); kk=k[mask]; vv=v[mask]; o=np.argsort(vv) if how in('max','min') else np.arange(len(vv))
    if how=='max': r[kk[o]]=vv[o]
    elif how=='min': r[kk[o[::-1]]]=vv[o[::-1]]
    else:
        sm=np.bincount(kk,vv,W*H); n=np.bincount(kk,minlength=W*H); r=np.where(n>0,sm/np.maximum(n,1),np.nan)
    return r.reshape(H,W)
def fill(a,n=3):
    for _ in range(n):
        p=np.pad(a,1,constant_values=np.nan); st=np.stack([p[1+i:p.shape[0]-1+i,1+j:p.shape[1]-1+j] for i in(-1,0,1) for j in(-1,0,1)])
        import warnings
        with warnings.catch_warnings(): warnings.simplefilter('ignore'); mm=np.nanmean(st,0)
        a=np.where(np.isnan(a),mm,a)
    return a
def save(a,lo,hi,name): Image.fromarray((np.clip((np.nan_to_num(a,nan=lo)-lo)/(hi-lo),0,1)*255).astype('uint8')).save(name)
gr=z<3.6
inte=fill(agg(I,gr&((c==2)|(c==1)),'mean')); save(inte,600,1450,out+'_int.png')
mx=fill(agg(z,z<4.2,'max')); 
lowz=fill(agg(z,np.ones(len(z),bool),'min'))
save(mx,1.6,3.4,out+'_low.png')
top=fill(agg(z,np.ones(len(z),bool),'max')); save(top,1,20,out+'_top.png')
gy,gx=np.gradient(top,px); hs=(1-0.7*gx+0.7*gy)/np.sqrt(1+gx**2+gy**2)/1.6; save(hs,0,1,out+'_hs.png')
gy,gx=np.gradient(lowz,px); hs=(1-3*gx+3*gy)/np.sqrt(1+9*gx**2+9*gy**2)/1.7; save(hs,0.2,1,out+'_lowhs.png'); print(W,H)
