import sys; sys.path.insert(0,'scripts')
from geo import *
import numpy as np, math
f=sys.argv[1]; lat0,lon0,half=float(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]); d=np.load(f); x0,y0=xy(lon0,lat0)
X=d['x']-x0; Y=d['y']-y0; Z=d['z']; I=d['inten'].astype(float); m=(np.hypot(X,Y)<half+25)&(Z<2.35)&(Z>1.5); X,Y,Z,I=X[m],Y[m],Z[m],I[m]
def prof(b,w=0.1,a=-9,c=9,v=I,q='mean'):
    r=math.radians(b); s=X*math.sin(r)+Y*math.cos(r); t=X*math.cos(r)-Y*math.sin(r); k=(abs(s)<half)&(t>a)&(t<c); ix=((t[k]-a)/w).astype(int); n=np.bincount(ix,minlength=int((c-a)/w)); return np.bincount(ix,v[k],int((c-a)/w))/np.maximum(n,1),n
best=None
for b in np.arange(5,10,0.02):
    p,n=prof(b); g=np.abs(np.diff(p)); sc=np.sum(g**2)
    zp,_=prof(b,v=Z); sc2=np.sum(np.diff(zp)**2)
    if best is None or sc>best[0]: best=(sc,b)
    if not hasattr(prof,'z') or sc2>prof.z[0]: prof.z=(sc2,b)
print('grid bearing of the street: from markings',round(best[1],2),' from kerbs',round(prof.z[1],2)); b=best[1]
w=0.05; p,n=prof(b,w); z,_=prof(b,w,v=Z)
for i in range(len(p)): 
    t=-9+(i+.5)*w
    if -7.2<t<7.5: print(f'{t:6.2f} n={n[i]:4d} z={z[i]:.3f} I={p[i]:6.0f} '+'#'*int((p[i]-1500)/50))
