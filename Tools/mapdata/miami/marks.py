import sys; sys.path.insert(0,'scripts')
from prof import stv
import numpy as np
f,s0,s1=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]); d=np.load(f); s,t=stv(d['x'],d['y']); m=(s>s0)&(s<s1)&(abs(t)<13)&(d['z']<2.4)&(d['z']>1.5); s,t,z,I=s[m],t[m],d['z'][m],d['inten'][m].astype(float)
def step(x,v,lo,hi,sign,hw=0.45):
    best=(0,None)
    for c in np.arange(lo,hi,0.02):
        a=v[(x>c-hw)&(x<c)]; b=v[(x>=c)&(x<c+hw)]
        if len(a)<15 or len(b)<15: continue
        q=sign*(np.median(b)-np.median(a))
        if q>best[0]: best=(q,c)
    return best[1]
R=[]
for a in np.arange(s0,s1-5,6):
    k=(s>=a)&(s<a+6); R.append((a+3,step(t[k],z[k],-7.2,-4.6,-1,0.35),step(t[k],I[k],1.6,3.4,-1),step(t[k],I[k],4.2,5.7,1),step(t[k],z[k],5,7,1,0.35)))
R=np.array(R,dtype=float); names=['W kerb','green W edge','green E edge','E kerb']; fit={}
sm=(s0+s1)/2
for j,n in enumerate(names):
    y=R[:,j+1]; g=~np.isnan(y); 
    for _ in range(3):
        c=np.polyfit(R[g,0]-sm,y[g],1); r=np.abs(y-np.polyval(c,R[:,0]-sm)); g=g&(r<max(0.12,2*np.nanmedian(r[g])))
    fit[n]=c; print(f'{n:13s} slope {np.degrees(np.arctan(c[0])):.3f} deg  t at middle {c[1]:.3f}  used {g.sum()}/{len(y)} rms {np.sqrt(np.mean((y[g]-np.polyval(c,R[g,0]-sm))**2)):.3f}')
sl=np.mean([fit[n][0] for n in ('green W edge','green E edge')]); print('street grid bearing = 7.13 -/+', np.degrees(np.arctan(sl)))
tt=t-sl*(s-sm); w=0.05; a0=-7.0; n=int(14.2/w); ix=((tt-a0)/w).astype(int); ok=(ix>=0)&(ix<n); cnt=np.bincount(ix[ok],minlength=n); I2=np.bincount(ix[ok],I[ok],n)/np.maximum(cnt,1); z2=np.array([np.median(z[ok][ix[ok]==i]) if cnt[i]>4 else np.nan for i in range(n)])
np.save('ept/prof_tmp.npy',np.column_stack([a0+(np.arange(n)+.5)*w,I2,z2,cnt]))
from PIL import Image,ImageDraw
W,H=1420,700; im=Image.new('RGB',(W,H),'white'); D=ImageDraw.Draw(im)
def X(v): return (v+7)*100
for i in range(1,n): 
    x0,x1=X(a0+(i-.5)*w),X(a0+(i+.5)*w)
    D.line([(x0,660-(I2[i-1]-1500)/8),(x1,660-(I2[i]-1500)/8)],fill=(0,90,200),width=2)
    if not (np.isnan(z2[i]) or np.isnan(z2[i-1])): D.line([(x0,300-(z2[i-1]-1.7)*900),(x1,300-(z2[i]-1.7)*900)],fill=(200,60,0),width=2)
for v in np.arange(-7,7.01,0.5): D.line([(X(v),670),(X(v),680 if v%1 else 690)],fill=(0,0,0)); 
for v in range(-7,8): D.text((X(v)-6,688),str(v),fill=(0,0,0)); D.line([(X(v),0),(X(v),670)],fill=(225,225,225))
im.save(sys.argv[4])
