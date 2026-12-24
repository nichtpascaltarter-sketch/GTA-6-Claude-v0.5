import sys,time,numpy as np
sys.path.insert(0,'scripts')
from ept import EPT
base,x0,y0,x1,y1,dmax,out=sys.argv[1:8]
t=time.time(); e=EPT(base); d=e.get(tuple(map(float,(x0,y0,x1,y1))),int(dmax),workers=10)
np.savez_compressed(out,**{k:(v.astype('f4') if k in('z',) else v) for k,v in d.items()})
print(len(d['x']),'points',round(time.time()-t,1),'s'); 
import collections; print(collections.Counter(d['cls'].tolist()).most_common(12))
