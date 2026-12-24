import sys; sys.path.insert(0,'scripts')
from prof import stv
import numpy as np
f=sys.argv[1]; g0=float(sys.argv[2]); d=np.load(f); s,t=stv(d['x'],d['y']); Z=d['z']-g0
for spec in sys.argv[3:]:
    n,a,b,t0,t1=spec.split(','); a,b,t0,t1=map(float,(a,b,t0,t1)); m=(s>a)&(s<b)&(t>t0)&(t<t1)&(Z>0.3)&(Z<22); z=Z[m]; h,e=np.histogram(z,bins=np.arange(0.3,22,0.1)); 
    pk=[(e[i]+0.05,h[i]) for i in range(1,len(h)-1) if h[i]>=h[i-1] and h[i]>h[i+1] and h[i]>max(25,0.012*len(z))]
    print(n,'pts',len(z),'ledges (height above sidewalk m: points):',' '.join(f'{p:.2f}:{c}' for p,c in pk),'max %.2f p99.8 %.2f'%(z.max(),np.percentile(z,99.8)))
