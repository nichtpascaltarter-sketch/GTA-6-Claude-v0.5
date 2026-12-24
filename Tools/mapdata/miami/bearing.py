import sys; sys.path.insert(0,'scripts')
from geo import *
import math
# independent of the county centreline: use a neutral frame rotated by 7.0 deg grid around the block centre
ox,oy=587265.71,2852286.05; b0=math.radians(7.0)
def loc(X,Y): dx,dy=X-ox,Y-oy; return dx*math.sin(b0)+dy*math.cos(b0), dx*math.cos(b0)-dy*math.sin(b0)
def step(x,v,lo,hi,sign,hw):
    best=(0,None)
    for c in np.arange(lo,hi,0.02):
        a=v[(x>c-hw)&(x<c)]; b=v[(x>=c)&(x<c+hw)]
        if len(a)<15 or len(b)<15: continue
        q=sign*(np.median(b)-np.median(a))
        if q>best[0]: best=(q,c)
    return best[1]
def fit(x,y,n):
    x=np.array(x,float); y=np.array([np.nan if v is None else v for v in y],float); g=~np.isnan(y)
    for _ in range(4):
        c=np.polyfit(x[g],y[g],1); r=np.abs(y-np.polyval(c,x)); g=(~np.isnan(y))&(r<max(0.1,2.0*np.nanmedian(r[g])))
    print(f'   {n:14s} grid bearing {7.0+math.degrees(math.atan(c[0])):.2f}  offset at origin {np.polyval(c,0):.2f}  used {g.sum()}/{len(y)}  rms {np.sqrt(np.mean((y[g]-np.polyval(c,x[g]))**2)):.3f}')
for f in ('ept/b1400_2021.npz','ept/b1400_2024.npz'):
    d=np.load(f); a,c=loc(d['x'],d['y']); z=d['z']; I=d['inten'].astype(float); print(f)
    m=(z>1.5)&(z<2.4)&(abs(c)<13); aa,cc,zz,ii=a[m],c[m],z[m],I[m]
    S=np.arange(-52,48,5); K=[(aa>=s)&(aa<s+5) for s in S]; X=S+2.5
    fit(X,[step(cc[k],zz[k],-7.2,-4.6,-1,0.35) for k in K],'W kerb'); fit(X,[step(cc[k],zz[k],4.8,7.0,1,0.35) for k in K],'E kerb')
    fit(X,[step(cc[k],ii[k],4.2,5.9,1,0.45) for k in K],'green E edge'); fit(X,[step(cc[k],ii[k],1.6,3.6,-1,0.45) for k in K],'green W edge')
    # facade planes: heights 7.8-9.8 m above the pavement, front-most dense plane
    for n,(p,q) in dict(b1420=(-20.3,-9.2),b1424=(-5.0,5.8),b1430=(9.8,21.0)).items():
        m=(z>4.9)&(z<12.5)&(a>p)&(a<q)&(c<-9.5)&(c>-14.5); X2=np.arange(p,q-0.9,1.0); Y=[]
        for s in X2:
            k=m&(a>=s)&(a<s+1.0); v=c[k]
            if k.sum()<10: Y.append(None); continue
            h,e=np.histogram(v,bins=np.arange(-14.5,-9.4,0.1)); Y.append(e[h.argmax()]+0.05)
        try: fit(X2+0.5,Y,n+' front')
        except Exception as ex: print(n,'fit failed',ex)
