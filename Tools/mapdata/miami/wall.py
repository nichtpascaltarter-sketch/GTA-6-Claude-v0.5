import sys; sys.path.insert(0,'scripts')
from prof import stv
from geo import *
import numpy as np
d=np.load(sys.argv[1]); s,t=stv(d['x'],d['y']); z=d['z']; I=d['inten'].astype(float); c=d['cls']
s0,s1=float(sys.argv[2]),float(sys.argv[3]); tl,th=float(sys.argv[4]),float(sys.argv[5])
print('s | wall t centre | base z W | base z E | top z | height W | thickness(>half) | promenade W edge t (intensity) ')
R=[]
for a in np.arange(s0,s1,3):
    k=(s>=a)&(s<a+3)&(t>tl)&(t<th)&(z<4); tt,zz,ii=t[k],z[k],I[k]
    best=None
    for q in np.arange(tl+1,th-1,0.05):
        m=(tt>q-0.12)&(tt<q+0.12)
        if m.sum()<4: continue
        l=(tt>q-1.0)&(tt<q-0.45); r=(tt>q+0.45)&(tt<q+1.0)
        if l.sum()<5 or r.sum()<5: continue
        top=np.median(zz[m]); bl=np.median(zz[l]); br=np.median(zz[r]); h=min(top-bl,top-br)
        if h>0.3 and (best is None or h>best[0]): best=(h,q,bl,br,top)
    if best is None: print(round(a+1.5),'no wall'); R.append((a+1.5,np.nan)); continue
    h,q,bl,br,top=best; near=(abs(tt-q)<0.8)&(zz>(bl+br)/2+h/2); th_=np.percentile(tt[near],97)-np.percentile(tt[near],3); cen=np.median(tt[near])
    # promenade: intensity of concrete (~1050) v grass (~1200): search west edge
    print(round(a+1.5,1),'|',round(cen,2),'|',round(bl,2),'|',round(br,2),'|',round(np.percentile(zz[near],90),2),'|',round(np.percentile(zz[near],90)-bl,2),'|',round(th_,2)); R.append((a+1.5,cen))
