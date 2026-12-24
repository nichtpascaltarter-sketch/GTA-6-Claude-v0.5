import sys; sys.path.insert(0,'scripts')
from prof import stv
import numpy as np
f,s0,s1,a,b,w=sys.argv[1],*map(float,sys.argv[2:7]); d=np.load(f); s,t=stv(d['x'],d['y']); m=(s>s0)&(s<s1)&(t>a)&(t<b); t=t[m]; z=d['z'][m]; I=d['inten'][m].astype(float); 
base=np.median(z[(t>-5)&(t<5)]); g=z<base+0.6
t,z,I=t[g],z[g],I[g]
for x in np.arange(a,b,w):
    k=(t>=x)&(t<x+w); 
    if k.sum()<3: print(round(x,2),k.sum()); continue
    print(f'{x+w/2:7.2f} n={k.sum():5d} z10={np.percentile(z[k],10):.3f} z50={np.median(z[k]):.3f} I50={np.median(I[k]):6.0f} I90={np.percentile(I[k],90):6.0f} '+'#'*int(np.median(I[k])/(I.max()/60)))
